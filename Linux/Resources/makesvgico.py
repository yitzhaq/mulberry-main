#!/usr/bin/env python3
# Copyright (c) 2026 Mulberry contributors. All rights reserved.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""Draw the 24, 32 and 48 pixel pictures of the icons from their SVG masters.

Usage: ./makesvgico.py [name ...]        (all of SVG/ if no name is given)
Then run "sh makeall" to compile the icons into icos.res.

Needs rsvg-convert (librsvg2-bin) and Pillow (python3-pil).

SVG/<name>.svg is drawn on the 16 pixel grid of the original icon and belongs
to RESXP/<name>.ico or RESLXP/<name>.ico. The original 16 pixel pictures in
that file are kept as they are; its larger 32-bit pictures are replaced.

Horizontal and vertical edges are moved to whole pixels, and the points between
them follow, so straight lines are sharp and only slopes and curves are smooth.
data-round says which way an edge halfway between two pixels goes: up, down or
in (towards the middle of the icon), for both directions or as "across down".

Masters may use rect, path (absolute commands only) and g with translate().
"""

import io
import math
import os
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET

from PIL import Image

GRID = 16
SIZES = (24, 32, 48)
OVERSAMPLE = 16
NUMBER = r"-?\d*\.?\d+"


def shift(command, values, dx, dy):
    """Move the coordinates of one path command."""
    if command == "H":
        return [v + dx for v in values]
    if command == "V":
        return [v + dy for v in values]
    if command == "A":
        return [v + (0, 0, 0, 0, 0, dx, dy)[i % 7] for i, v in enumerate(values)]
    return [v + (dy if i % 2 else dx) for i, v in enumerate(values)]


def shapes(element, dx=0, dy=0):
    """List the drawn elements with their paths, in icon coordinates."""
    result = []
    for child in element:
        tag = child.tag.split("}")[1]
        if tag == "g":
            x, y = map(float, re.fullmatch(rf"translate\(({NUMBER}) ({NUMBER})\)", child.get("transform")).groups())
            result += shapes(child, dx + x, dy + y)
        elif tag == "rect":
            x, y, w, h = (float(child.get(name)) for name in ("x", "y", "width", "height"))
            path = [("M", [x, y]), ("H", [x + w]), ("V", [y + h]), ("H", [x]), ("Z", [])]
            result.append((child, [(c, shift(c, v, dx, dy)) for c, v in path]))
        elif tag == "path":
            path = []
            for command, text in re.findall(r"([A-Za-z])([^A-Za-z]*)", child.get("d")):
                if command not in "MLHVCSAZ":
                    sys.exit(f"Path command {command} is not supported")
                path.append((command, shift(command, [float(v) for v in re.findall(NUMBER, text)], dx, dy)))
            result.append((child, path))
        else:
            sys.exit(f"Element {tag} is not supported")
    return result


def straight_edges(path):
    """Find the x of the vertical edges and the y of the horizontal ones."""
    xs, ys = set(), set()
    x = y = start_x = start_y = 0

    def line(to_x, to_y):
        if to_x == x and to_y != y:
            xs.add(x)
        if to_y == y and to_x != x:
            ys.add(y)

    for command, values in path:
        if command in "ML":
            for i in range(0, len(values), 2):
                if command == "M" and i == 0:
                    start_x, start_y = values[:2]
                else:
                    line(values[i], values[i + 1])
                x, y = values[i], values[i + 1]
        elif command == "H":
            line(values[-1], y)
            x = values[-1]
        elif command == "V":
            line(x, values[-1])
            y = values[-1]
        elif command == "Z":
            line(start_x, start_y)
            x, y = start_x, start_y
        else:
            x, y = values[-2:]
    return xs, ys


def fit(edges, size, mode):
    """Return the function that moves a coordinate so that the edges fall on whole pixels."""
    if mode not in ("up", "down", "in"):
        sys.exit(f"data-round={mode} is not supported")
    if not edges:
        return lambda v: v
    scale = size / GRID
    edges = sorted(edges)
    middle = (edges[0] + edges[-1]) / 2

    def pixel(v):
        low = math.floor(v * scale)
        if v * scale - low != 0.5:
            return math.floor(v * scale + 0.5)
        return low + (mode == "up" or (mode == "in" and v < middle))

    fitted = [(v, pixel(v) / scale) for v in edges]

    def move(v):
        if v <= fitted[0][0]:
            return v + fitted[0][1] - fitted[0][0]
        if v >= fitted[-1][0]:
            return v + fitted[-1][1] - fitted[-1][0]
        for (a, to_a), (b, to_b) in zip(fitted, fitted[1:]):
            if a <= v <= b:
                return to_a + (to_b - to_a) * (v - a) / (b - a)

    return move


def render(master, size):
    """Draw a master at the given size."""
    root = ET.parse(master).getroot()
    drawn = shapes(root)
    xs, ys = set(), set()
    for _, path in drawn:
        path_xs, path_ys = straight_edges(path)
        xs |= path_xs
        ys |= path_ys
    modes = root.get("data-round").split()
    move_x, move_y = fit(xs, size, modes[0]), fit(ys, size, modes[-1])

    def same(v):
        return v

    svg = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {GRID} {GRID}" shape-rendering="crispEdges">'
    for element, path in drawn:
        d = ""
        for command, values in path:
            moves = {"H": [move_x], "V": [move_y], "A": [same] * 5 + [move_x, move_y]}.get(command, [move_x, move_y])
            d += command + " ".join(f"{moves[i % len(moves)](v):.5g}" for i, v in enumerate(values))
        style = "".join(f' {name}="{element.get(name)}"' for name in ("fill", "fill-rule", "fill-opacity") if element.get(name))
        svg += f'<path{style} d="{d}"/>'
    svg += "</svg>"

    # Averaging a large hard-edged picture leaves no seams between touching shapes
    large = str(size * OVERSAMPLE)
    png = subprocess.run(["rsvg-convert", "-w", large, "-h", large], input=svg.encode(), capture_output=True, check=True).stdout
    picture = Image.open(io.BytesIO(png)).convert("RGBA").convert("RGBa")
    return picture.resize((size, size), Image.BOX).convert("RGBA")


def dib(picture):
    """Store a picture the way an .ico file does: 32-bit rows bottom up, then the mask."""
    size = picture.width
    rows = picture.transpose(Image.FLIP_TOP_BOTTOM)
    pixels = bytearray(rows.tobytes("raw", "BGRA"))
    mask = b""
    alpha = rows.getchannel("A").tobytes()
    for y in range(size):
        bits = "".join("0" if a else "1" for a in alpha[y * size:(y + 1) * size])
        mask += int(bits.ljust((size + 31) // 32 * 32, "0"), 2).to_bytes((size + 31) // 32 * 4, "big")
    return struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, len(pixels) + len(mask), 0, 0, 0, 0) + pixels + mask


def update(name):
    """Replace the larger pictures of an icon."""
    ico = next(f"{folder}/{name}.ico" for folder in ("RESXP", "RESLXP") if os.path.exists(f"{folder}/{name}.ico"))
    with open(ico, "rb") as f:
        data = f.read()
    entries = []
    for i in range(struct.unpack_from("<H", data, 4)[0]):
        entry = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
        body = data[entry[7]:entry[7] + entry[6]]
        if entry[0] == GRID or struct.unpack_from("<H", body, 14)[0] != 32:
            entries.append((entry[:6], body))
    for size in SIZES:
        entries.append(((size, size, 0, 0, 1, 32), dib(render(f"SVG/{name}.svg", size))))

    offset = 6 + 16 * len(entries)
    header = struct.pack("<HHH", 0, 1, len(entries))
    for entry, body in entries:
        header += struct.pack("<BBBBHHII", *entry, len(body), offset)
        offset += len(body)
    with open(ico, "wb") as f:
        f.write(header + b"".join(body for _, body in entries))


def main():
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    for name in sys.argv[1:] or sorted(f[:-4] for f in os.listdir("SVG") if f.endswith(".svg")):
        update(name)


if __name__ == "__main__":
    main()
