/*
    Copyright (c) 2007 Cyrus Daboo. All rights reserved.
    
    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at
    
        http://www.apache.org/licenses/LICENSE-2.0
    
    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <endian.h>
#include <stdint.h>

#include <iostream>
#include <string>
#include <fstream>
#include <vector>

using namespace std;

void doIcon(const string& resid, const string& filename );

int main()
{
  string resid, filename, restype, discardable;
  cout << "#include <JXPM.h>" << endl;

  cin >> resid >> restype >> discardable >> filename;
  while (!cin.eof()) {
    if (restype == "ICON") {
      doIcon(resid, filename);
    } else {
      cerr << "Unknown restype (" << restype << " for Resource " << resid << endl;
    }
    cin >> resid >> restype >> discardable >> filename;
  }
}

static const char* cHexChar = "0123456789ABCDEF";

#if 0
void doIcon(const string& resid, const string& filename )
{
  string iconname, line;
  
  ifstream icofile(filename.c_str(), ios::in | ios::binary);
  if (!icofile.good()) {
    cerr << "Couldn't open " <<'"'<< filename <<'"'<< endl;
    return;
  }
  cout << "/* From file: " << filename << " */" << endl;
  iconname =  resid.substr(2, resid.length() - 2);
  cout << "static unsigned char " << iconname << "Data[] = {" << endl;
  
  unsigned char byte;
  byte = icofile.get();
  bool first = true;
  unsigned long ctr = 0;
  while (!icofile.eof()) {
  	if (first)
  		first = false;
  	else
  		cout << ", ";
  	if (ctr++ % 16 == 0)
  		cout << endl;
  	cout << "0x" << cHexChar[(byte >> 4) & 0x0F] << cHexChar[byte & 0x0F];
  	byte = icofile.get();
  }
  cout << "};" << endl;

  cout << "JICO " << iconname << "("<<iconname<<"Data);" << endl << endl;
}

#else

unsigned char SwapBytes(unsigned char x);
unsigned char SwapBytes(unsigned char x)
{
	return x;
}

uint16_t SwapBytes(uint16_t x);
uint16_t SwapBytes(uint16_t x)
{
	return le16toh(x);
}

uint32_t SwapBytes(uint32_t x);
uint32_t SwapBytes(uint32_t x)
{
	return le32toh(x);
}

#pragma pack( push, 2 )
#pragma pack( 2 )
struct SIconEntry
{
	unsigned char	bWidth;               // Width of the image
	unsigned char	bHeight;              // Height of the image (times 2)
	unsigned char	bColorCount;          // Number of colors in image (0 if >=8bpp)
	unsigned char	bReserved;            // Reserved
	uint16_t	wPlanes;              // Color Planes
	uint16_t	wBitCount;            // Bits per pixel
	uint32_t	dwBytesInRes;         // how many bytes in this resource?
	uint32_t	dwOffset;             // the byte offset to the bitmap
};

struct SIconFamily
{
	uint16_t			idReserved;   // Reserved
	uint16_t			idType;       // resource type (1 for icons)
	uint16_t			idCount;      // how many images?
	SIconEntry				idEntries[1]; // the entries for each image
};
#pragma pack( pop )

struct SBitmapInfoHeader
{
  uint32_t   biSize; 
  uint32_t   biWidth; 
  uint32_t   biHeight; 
  uint16_t  biPlanes; 
  uint16_t  biBitCount; 
  uint32_t   biCompression; 
  uint32_t   biSizeImage; 
  uint32_t   biXPelsPerMeter; 
  uint32_t   biYPelsPerMeter; 
  uint32_t   biClrUsed; 
  uint32_t   biClrImportant; 
}; 

struct RGBQUAD
{
	unsigned char red;
	unsigned char green;
	unsigned char blue;
	unsigned char reserved;
};

uint32_t DIBNumColors( SBitmapInfoHeader* lpbi );
uint32_t DIBNumColors( SBitmapInfoHeader* lpbi )
{
    uint32_t wBitCount;
    uint32_t dwClrUsed;

    dwClrUsed = SwapBytes(lpbi->biClrUsed);

    if (dwClrUsed)
        return dwClrUsed;

    wBitCount = SwapBytes(lpbi->biBitCount);

    switch (wBitCount)
    {
        case 1: return 2;
        case 4: return 16;
        case 8:	return 256;
        default:return 0;
    }
    return 0;
}

uint32_t PaletteSize( SBitmapInfoHeader* lpbi );
uint32_t PaletteSize( SBitmapInfoHeader* lpbi )
{
    return ( DIBNumColors( lpbi ) * sizeof( RGBQUAD ) );
}

unsigned char* FindDIBBits( SBitmapInfoHeader* lpbi );
unsigned char* FindDIBBits( SBitmapInfoHeader* lpbi )
{
   return (unsigned char*)(lpbi) + SwapBytes(lpbi->biSize) + PaletteSize( lpbi );
}

#define WIDTHBYTES(bits)      ((((bits) + 31)>>5)<<2)

uint32_t BytesPerLine( SBitmapInfoHeader* lpbi );
uint32_t BytesPerLine( SBitmapInfoHeader* lpbi )
{
    return WIDTHBYTES(SwapBytes(lpbi->biWidth) * SwapBytes(lpbi->biPlanes) * SwapBytes(lpbi->biBitCount));
}

void WriteHex(unsigned char c);
void WriteHex(unsigned char c)
{
	cout << cHexChar[(c >> 4) & 0x0F] << cHexChar[c & 0x0F];
}

void WriteHex(uint32_t l);
void WriteHex(uint32_t l)
{
	cout << "0x";
	WriteHex((unsigned char)((l >> 24) & 0xFF));
	WriteHex((unsigned char)((l >> 16) & 0xFF));
	WriteHex((unsigned char)((l >> 8) & 0xFF));
	WriteHex((unsigned char)((l) & 0xFF));
	cout << ", ";
}

void doIcon(const string& resid, const string& filename )
{
	string iconname, line;

	ifstream icofile(filename.c_str(), ios::in | ios::binary);
	if (!icofile.good()) {
		cerr << "Couldn't open " <<'"'<< filename <<'"'<< endl;
		return;
	}

	// Read all data into buffer
	const unsigned long cBufferSize = 30 * 1024;
	unsigned char* buffer = new unsigned char [cBufferSize];
	icofile.read((char*)buffer, cBufferSize);

	// Get pointer to family structure
	SIconFamily* family = (SIconFamily*)(buffer);
	if (SwapBytes(family->idType) != 1)
	{
		cerr << "Could not find icons in \"" << filename << "\"" << endl;
		return;
	}

	// Count entries with 32-bit depth
	vector<uint32_t> entry_count;
	for(int i = 0; i < SwapBytes(family->idCount); i++)
	{
		// Find one that matches the size and is not a 16-colour variant
		SIconEntry* entry = &family->idEntries[i];

		// Locate bitmap header
		SBitmapInfoHeader* hdr = reinterpret_cast<SBitmapInfoHeader*>(((unsigned char*)family) + SwapBytes(entry->dwOffset));
		if (SwapBytes(hdr->biBitCount) == 0x20)
			entry_count.push_back(SwapBytes(entry->bWidth));
	}

	// Do nothing if no 32-bit icon
	if (entry_count.size() == 0)
	{
		cerr << "Could not find 32-bit icons in \"" << filename << "\"" << endl;
		return;
	}

	// Write header for data
	cout << "/* From file: " << filename << " */" << endl;
	iconname =  resid.substr(2, resid.length() - 2);
	cout << "static unsigned long " << iconname << "Data[] = {" << endl;
	
	// Write length *size
	WriteHex((uint32_t) entry_count.size());
	for(vector<uint32_t>::const_iterator iter = entry_count.begin(); iter != entry_count.end(); iter++)
	{
		WriteHex(*iter);
	}
	
	// Write each entry
	for(int i = 0; i < SwapBytes(family->idCount); i++)
	{
		// Find one that matches the size and is not a 16-colour variant
		SIconEntry* entry = &family->idEntries[i];

		// Locate bitmap header
		SBitmapInfoHeader* hdr = reinterpret_cast<SBitmapInfoHeader*>(((unsigned char*)family) + SwapBytes(entry->dwOffset));
		if (SwapBytes(hdr->biBitCount) == 0x20)
		{
			cout << endl;

	    	uint32_t size = SwapBytes(entry->bWidth);
	    	uint32_t bpl = BytesPerLine(hdr);
			unsigned char* lpXOR = FindDIBBits(hdr);
			unsigned long ctr = 0;
			for(unsigned long y = 0; y < size; y++)
			{
				for(unsigned long x = 0; x < size; x++)
				{
					if (ctr++ % 4 == 0)
						cout << endl;

					uint32_t pixel = *(uint32_t*)(lpXOR + bpl * (size - 1 - y) + x * 4);
					pixel = SwapBytes(pixel);
					WriteHex(pixel);
				}
			}
		}
	}
	
	// Write trailer
	cout << endl << "0x00, 0x00, 0x00, 0x00};" << endl;

	cout << "JICO " << iconname << "("<<iconname<<"Data);" << endl << endl;
}

#endif
