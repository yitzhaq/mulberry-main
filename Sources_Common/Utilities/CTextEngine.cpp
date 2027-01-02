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


// CTextEngine.cpp - various text processing actions

#include "CTextEngine.h"

#include "CStringUtils.h"

#include "cdstring.h"

#include <limits.h>
#include <strstream>
#include <algorithm>

extern const char* cSpace;

long CTextEngine::sSpacesPerTab = 8;
cdstring CTextEngine::sCurrentPrefix;

// Move a forced break to the start of a utf8 character
long CTextEngine::UTF8Break(const char* text, long count)
{
	long result = count;
	while((result > 0) && ((text[result] & 0xC0) == 0x80))
		result--;
	return result ? result : count;
}

// Is this line a usenet signature separator
bool CTextEngine::IsSigDash(const char* text, long remaining)
{
	return (remaining >= 3) && (::strncmp(text, "-- ", 3) == 0) && ((remaining == 3) || (text[3] == lendl1));
}

// Flowed text has no lines longer than 78 (RFC 3676) unless its paragraphs have been joined
bool CTextEngine::IsJoined(const char* text, unsigned long length)
{
	const unsigned long cMaxFlowed = 78;
	unsigned long line_length = 0;
	bool can_wrap = false;
	for(unsigned long i = 0; i < length; i++)
	{
		if ((text[i] == '\r') || (text[i] == '\n'))
		{
			line_length = 0;
			can_wrap = false;
		}

		// Count characters not bytes
		else if (((text[i] & 0xC0) != 0x80) && (++line_length > cMaxFlowed) && can_wrap)
			return true;
		else if ((text[i] == ' ') && (line_length > 1))
			can_wrap = true;

		// Quoted lines are never joined
		else if ((text[i] == '>') && (line_length == 1))
		{
			while((i + 1 < length) && (text[i + 1] != '\r') && (text[i + 1] != '\n'))
				i++;
		}
	}

	return false;
}

// Get what must be in front of a line of flowed text (RFC 3676)
cdstring CTextEngine::FlowedStart(const char* text, long remaining, bool soft, cdstring& quote, long& quoted)
{
	quoted = 0;
	if (!soft)
	{
		// Look for quote marks already in text
		while((quoted < remaining) && (text[quoted] == '>'))
			quoted++;
		quote.assign(text, quoted);
		if (quoted)
		{
			quote += ' ';
			if ((quoted < remaining) && (text[quoted] == ' '))
				quoted++;
		}
	}

	// All lines of a paragraph must have the same quote marks
	else if (!quote.empty())
		return quote;

	// Stuff a space if the text would look like something else
	if (remaining && ((*text == ' ') || (soft && (*text == '>')) || (::strncmp(text, "From ", 5) == 0)))
		return " ";
	else
		return cdstring::null_str;
}

const char* CTextEngine::WrapLines(const char* text, unsigned long length, unsigned long wrap_len, bool flowed, bool delsp)
{
	// Create stream to handle writing
	std::ostrstream out;

	// Make wrap length safe
	if (wrap_len == 0)
		wrap_len = 998;

	// Loop over all text and wrap
	long remaining = length;

	// Loop over all input chars
	long lastSpace = -1;
	long count = 0;
	const char* endLine = text;

	// Quote marks and extra spaces of flowed text
	bool soft = false;
	cdstring quote;
	long quoted = 0;
	cdstring start;
	if (flowed)
		start = FlowedStart(text, remaining, soft, quote, quoted);

	// Loop while waiting for line break or exceed of wrap length
	while(true)
	{
		if (remaining - count == 0)
		{
			// If flowed don't output trailing spaces
			if (flowed && (soft || !IsSigDash(text + quoted, count - quoted)))
			{
				while(count && (text[count - 1] == ' '))
					count--;
			}

			// Output remainder of entire text
			if (count)
				out << start;
			out.write(text, count);
			remaining = 0;
			break;
		}
		else if (*endLine == lendl1)
		{
			// If flowed don't output trailing spaces
			long write_count = count;
			if (flowed)
			{
				// Special case usenet signature
				if (!soft && IsSigDash(text + quoted, count - quoted))
				{
					// Allow this to be passed through
				}
				else
				{
					const char* trail = endLine - 1;
					while(write_count && (*trail == ' '))
					{
						trail--;
						write_count--;
					}
				}
			}

			// Output remainder of line
			if (write_count)
				out << start;
			out.write(text, write_count);
			remaining -= count;
			text += count;
			count = 0;

			// Punt over line end
#if OS_LINE_END != OS_CRLF
			text++;
			remaining--;
#else
			text += 2;
			remaining -= 2;
#endif

			// Add CRLF to force wrap
			out.write(os_endl, os_endl_len);

			// Reset line counters
			endLine = text;
			lastSpace = -1;
			soft = false;
			if (flowed)
				start = FlowedStart(text, remaining, soft, quote, quoted);
		}
		
		// Now allow lines without spaces upto 990 characters long to prevent wrapping
		// of long URLs
		else if ((((unsigned long)(start.length() + count) >= wrap_len) && (lastSpace > quoted) && (!flowed || (lastSpace < count - 1))) ||
				(start.length() + count > 990))
		{
			// Flowed lines keep their spaces so that the text is the same when joined
			if (flowed)
			{
				bool at_space = (lastSpace > quoted) && (lastSpace < count - 1);
				count = at_space ? lastSpace + 1 : UTF8Break(text, count - 1);
				out << start;
				out.write(text, count);

				// RFC 3676: Add space to be deleted to mark line as flowed
				if (delsp)
					out.put(' ');
				soft = true;
			}

			// Output upto last space
			else if (lastSpace > 0)
			{
				// Adjust count
				count = lastSpace;
				if (count < 0)
					count = 0;

				// Strip trailing spaces
				long non_space_count = count;
				const char* s = text + count - 1;
				while(non_space_count && ((*s == ' ') || (*s == '\t')))
				{
					s--;
					non_space_count--;
				}
				// Copy line to buffer without trailing SP & then add CR
				out.write(text, non_space_count);

				// Skip spaces
				s = text + count;

				// Check that next line does not start with spaces
				while((*s == ' ') && (remaining - count > 0))
				{
					s++;
					count++;
				}
			}
			else
			{
				// Copy whole line to buffer & bump down to not loose characters at end
				count = UTF8Break(text, count - 1);
				out.write(text, count);
			}

			remaining -= count;
			text += count;
			count = 0;

			// Add CRLF to force wrap
			out.write(os_endl, os_endl_len);

			// Reset line counters
			endLine = text;
			lastSpace = -1;
			if (flowed)
				start = FlowedStart(text, remaining, soft, quote, quoted);
		}
		else
		{
			if (flowed ? (*endLine == ' ') : isspace((unsigned char)*endLine))
				lastSpace = count;
			endLine++;
			count++;
		}
	}

	out << std::ends;
	return out.str();
}

// Remove what was only added to lines for flowed text (RFC 3676)
const char* CTextEngine::UnflowLines(const char* text, unsigned long length)
{
	std::ostrstream out;

	const char* s = text;
	const char* end = text + length;
	while(s < end)
	{
		// Punt over stuffed space
		if (*s == ' ')
			s++;

		const char* line_end = std::find(s, end, lendl1);

		// Do not output trailing spaces, except for usenet signature
		const char* write_end = line_end;
		const char* p = s;
		while((p < line_end) && (*p == '>'))
			p++;
		if ((p > s) && (p < line_end) && (*p == ' '))
			p++;
		if (!IsSigDash(p, end - p))
		{
			while((write_end > s) && (write_end[-1] == ' '))
				write_end--;
		}
		out.write(s, write_end - s);

		// Copy line end
		s = line_end;
		if (s < end)
		{
			out.write(os_endl, os_endl_len);
			s += os_endl_len;
		}
	}

	out << std::ends;
	return out.str();
}

const char* CTextEngine::UnwrapLines(const char* text, unsigned long length)
{
	std::ostrstream out;

	const char* s = text;
	char last_char = 0;
	unsigned long count = 0;

	while(count < length)
	{
		// Check for single CRLF
		if (*s == lendl1)
		{
#if OS_LINE_END != OS_CRLF
			// Punt past it
			s++;
			count++;
#else
			// Punt past CRLF
			s += 2;
			count += 2;
#endif
			// Check for paragraph or line end
			if (*s == lendl1)
			{
				// Output the original CRLF
				out.write(os_endl, os_endl_len);

				// Copy remaining CRLFs to stream
				while((count < length) && ((*s == '\r') || (*s == '\n')))
				{
					out << *s++;
					count++;
				}
			}

			// If end do nothing - will fall through loop
			else if (!*s)
				;
			
			// Look for a space or tab which could imply formatted text (e.g. a table, bullet list etc)
			else if (isspace(*s))
				// Output the original CRLF
				out.write(os_endl, os_endl_len);
			
			// Add space if not flowed
			else if (last_char != ' ')
				// Insert space
				out.put(' ');

			// Pretend last char is an end of line				
			last_char = lendl1;
		}
		else
		{
			last_char = *s++;
			out.put(last_char);
			count++;
		}
	}

	// Must end the entire block with a CRLF
	out.write(os_endl, os_endl_len);

	out << std::ends;
	return out.str();
}

const char* CTextEngine::QuoteLines(const char* text, unsigned long length,
									unsigned long wrap_len, const cdstring& prefix,
									const cdstrvect* recognise, bool original_flowed)
{
	// Make wrap length safe
	if (wrap_len == 0)
		wrap_len = 998;

	// Fake input parameter for now...
	cdstrvect prefix_matches;
	if (recognise)
		prefix_matches = *recognise;
	bool found = false;
	for(cdstrvect::const_iterator iter = prefix_matches.begin(); (iter != prefix_matches.end()) && !found; iter++)
		found = (*iter == prefix);
	if (!found)
		prefix_matches.push_back(prefix);

	// Create stream to handle writing
	std::ostrstream out;

	// Loop over all text and wrap
	bool first = true;
	long remaining = length;
	long prefix_length = prefix.length();
	long last_prefix_depth = -1;

	// Adjust prefix length for tabs
	if (prefix_length)
	{
		long tab_cnt = std::count(prefix.c_str(), prefix.c_str() + prefix_length, '\t');
		prefix_length += (sSpacesPerTab - 1) * tab_cnt;
	}

	// Loop over all input chars
	long lastSpace = -1;
	long lastCRLF = -1;
	long count = 0;
	const char* endLine = text;
	long prefixed = 0;
	long partial_line = 0;
	long prefix_depth = 0;
	long padding = -1;
	bool crlf_run = false;
	bool rewrap = false;
	bool add_space = false;
	bool last_line_flowed = false;

	// Every line end of joined text is the end of a paragraph
	bool joined = original_flowed && IsJoined(text, length);

	// Loop while waiting for line break or exceed of wrap length
	while(true)
	{
		if (remaining - count == 0)
		{
			// Output remainder of entire text
			if (add_space)
			{
				out.put(' ');
				add_space = false;
			}
			out.write(text, count);
			break;
		}
		else if (first || (*endLine == lendl1))
		{
			long current_line_length = count;

			if (!first)
			{
				// Detect flowed line: ends with trailing space before CRLF
				// But not signature separator "-- "
				last_line_flowed = original_flowed && (count > 0) &&
					(text[count - 1] == ' ') && !IsSigDash(text, remaining);

				// Output remainder of line
				if (add_space)
				{
					out.put(' ');
					add_space = false;
				}
				out.write(text, count);
				remaining -= count;
				text += count;
				count = 0;

				// Punt over line end
				if (*text == lendl1)
				{
					text++;
					remaining--;
				}
#if OS_LINE_END == OS_CRLF
				if (remaining && (*text == lendl2))
				{
					text++;
					remaining--;
				}
#endif
				if (!remaining)
				{
					// Output last line end
					out.write(os_endl, os_endl_len);
					break;
				}
			}

			// Determine next prefix depth
			const char* line_start = text;
			long line_remaining = remaining;
			prefix_depth = GetPrefixDepth(text, remaining, prefix_matches);

			if (!remaining)
				break;

			// Keep indentation of quoted text
			const char* indent = GetPrefixIndent(line_start, line_remaining, prefix_matches, padding);
			if (*text == lendl1)
				indent = NULL;

			// Check distance between last CRLF and this and force rewrap off if it might be end of para
			if ((unsigned long)(lastCRLF - remaining) < wrap_len - 10)
				rewrap = false;
			lastCRLF = remaining;

			// Check current prefix depth against last prefix depth
			// For original flowed text, join consecutive flowed lines at same depth
			if ((prefix_depth != last_prefix_depth) ||
				(joined && !sCurrentPrefix.compare_start(">")) ||
				(!rewrap && !last_line_flowed) ||
				IsSigDash(text, remaining))
			{
				// Output line end if not first line
				if (!first)
					out.write(os_endl, os_endl_len);
				partial_line = 0;
				rewrap = false;

				// Update last depth
				last_prefix_depth = prefix_depth;

				// Add prefix + 1
				AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed, indent);

				// Adjust prefix counter length for prefixes longer than wrap length
				if ((unsigned long)prefixed >= wrap_len)
					prefixed = (wrap_len > 16) ? wrap_len - 16 : 0;

				crlf_run = (*text == lendl1);
			}
			else
			{
				// Check for run of line ends
				if (*text == lendl1)
				{
			 		// Recover last line end
					out.write(os_endl, os_endl_len);
					partial_line = 0;

					// Add prefix + 1
					AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed);

					// Adjust prefix counter length for prefixes longer than wrap length
					if ((unsigned long)prefixed >= wrap_len)
						prefixed = (wrap_len > 16) ? wrap_len - 16 : 0;

					crlf_run = true;
					rewrap = false;
				}
				else if (crlf_run)
				{
			 		// Recover last line end
					out.write(os_endl, os_endl_len);
					partial_line = 0;

					// Add prefix + 1
					AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed, indent);

					// Adjust prefix counter length for prefixes longer than wrap length
					if ((unsigned long)prefixed >= wrap_len)
						prefixed = (wrap_len > 16) ? wrap_len - 16 : 0;

					crlf_run = false;
				}
				else
				{
					if (last_line_flowed)
					{
						// Flowed line — trailing space already in output
						partial_line += current_line_length;
					}
					else
					{
						// Rewrap join — add space between lines
						add_space = true;
						partial_line += current_line_length + 1;
					}
				}
			}

			// Reset line counters
			endLine = text;
			lastSpace = -1;
			first = false;
		}
		else if ((unsigned long)(prefixed + partial_line + count) >= wrap_len)
		{
			// Output upto last space
			if ((lastSpace > 0) || partial_line)
			{
				// Adjust count
				count = lastSpace;
				if (count < 0)
					count = 0;

				// Strip trailing spaces
				long non_space_count = count;
				const char* s = text + count - 1;
				while(non_space_count && ((*s == ' ') || (*s == '\t')))
				{
					s--;
					non_space_count--;
				}
				// Copy line to buffer without trailing SP & then add CR
				if (add_space && non_space_count)
					out.put(' ');
				add_space = false;
				out.write(text, non_space_count);

				// Check that next line does not start with spaces
				if (lastSpace > 0)
				{
					s = text + count;
					while((*s == ' ') && (remaining - count > 0))
					{
						s++;
						count++;
					}
				}
			}
			else
			{
				// Copy whole line to buffer & bump down twice to not loose characters at end
				if (add_space)
				{
					out.put(' ');
					add_space = false;
				}
				
				// Take care => count may be 1 so force it out
				if (count > 1)
					count = UTF8Break(text, count - 1);
				out.write(text, count);
			}

			// Add line end to force wrap
			out.write(os_endl, os_endl_len);
			partial_line = 0;

			// Force into wrap mode
			rewrap = true;

			// Reset line counters
			remaining -= count;
			text += count;
			count = 0;
			endLine = text;
			lastSpace = -1;

			// Add prefix + 1
			if (remaining)
			{
				AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed);

				// Adjust prefix counter length for prefixes longer than wrap length
				if ((unsigned long)prefixed >= wrap_len)
					prefixed = (wrap_len > 16) ? wrap_len - 16 : 0;
			}
		}
		else
		{
			if (isspace((unsigned char)*endLine))
				lastSpace = count;
			endLine++;
			count++;
		}
	}

	out << std::ends;
	return out.str();
}

const char* CTextEngine::UnquoteLines(const char* text, unsigned long length, const char* prefix)
{
	// Check for empty prefix
	if (!prefix || !*prefix)
		return ::strndup_new(text, length);

	std::ostrstream out;
	long prefix_length = ::strlen(prefix);
	const char* s = text;
	unsigned long count = 0;
	bool space_punt = (prefix[prefix_length - 1] != ' ');

	while(count < length)
	{
		// Check for prefix
		if (::strncmp(prefix, s, prefix_length) == 0)
		{
			s += prefix_length;
			count += prefix_length;

			// Punt over space
			if (space_punt && (count < length) && (*s == ' '))
			{
				s++;
				count++;
			}
		}

		// Punt to end of line
		while((count < length) && (*s != lendl1))
		{
			out.put(*s++);
			count++;
		}

		// Punt to start of next line
		while((count < length) && ((*s == '\r') || (*s == '\n')))
		{
			out.put(*s++);
			count++;
		}
	}

	out << std::ends;
	return out.str();
}

// Remove lines that start with a quote character
const char* CTextEngine::StripQuotedLines(const char* text, const cdstrvect& quotes)
{
	std::ostrstream out;
	
	// Start of text => start of line
	bool line_start = true;
	const char* p = text;
	while(*p)
	{
		// Look for line end
		if ((*p == '\r') || (*p == '\n'))
		{
			out << *p++;
			line_start = true;
			continue;
		}

		// Punt whitespace at start of line
		else if (line_start && isspace(0xFF & *p))
		{
			out << *p++;
			continue;
		}
		
		// Look for quotes at start of line
		else if (line_start)
		{
			// Turn off line start at this point so we can cycle back through this line and copy it out
			// if it is not found to be quoted
			line_start = false;
			
			// Look for quotes
			bool got_quote = false;
			for(cdstrvect::const_iterator iter = quotes.begin(); !got_quote && (iter != quotes.end()); iter++)
				got_quote = (::strncmp(p, *iter, (*iter).length()) == 0);
			
			// Punt line if quote found
			if (got_quote)
			{
				while(*p)
				{
					if ((*p == '\r') || (*p == '\n'))
						break;
					p++;
				}
			}
		}
		
		// Just output the char of the unquoted line
		else
			out << *p++;
	}
	
	out << std::ends;
	return out.str();
}

long CTextEngine::GetPrefixDepth(const char*& text, long& remaining, const cdstrvect& matches)
{
	// Determine next prefix depth
	bool loop_more = true;
	long prefix_depth = 0;
	const char* prefix_start = text;
	sCurrentPrefix = cdstring::null_str;

	// Policy must start with a prefix character
	// Trailing spaces/tabs are merged into prefix

	while(loop_more && remaining)
	{
		loop_more = false;

		// Compare with possible matches
		for(cdstrvect::const_iterator iter = matches.begin(); iter != matches.end(); iter++)
		{
			size_t str_len = (*iter).length();
			if (str_len && (::strncmp(text, (*iter).c_str(), str_len) == 0))
			{
				loop_more = true;
				prefix_depth++;

				// Bump past prefix
				text += str_len;
				remaining -= str_len;

				// Bump past any space or tabs
				while(remaining && ((*text == ' ') || (*text == '\t')))
				{
					text++;
					remaining--;
				}
				break;
			}
		}
	}

	// Bump past any trailing space or tabs if prefix was found
	if (prefix_start != text)
	{
		while(remaining && ((*text == ' ') || (*text == '\t')))
		{
			text++;
			remaining--;
		}
	}

	sCurrentPrefix.assign(prefix_start, text - prefix_start);

	return prefix_depth;
}

// Number of spaces that follow other prefixes than > in all lines up to the next one without such a prefix
long CTextEngine::GetPrefixPadding(const char* text, long remaining, const cdstrvect& matches)
{
	cdstring saved_prefix = sCurrentPrefix;
	long padding = LONG_MAX;

	while(remaining)
	{
		GetPrefixDepth(text, remaining, matches);

		// Find end of last prefix which is not >
		const char* start = sCurrentPrefix.c_str();
		const char* p = start + sCurrentPrefix.length();
		while((p != start) && ::strchr("> \t", *(p - 1)))
			p--;
		if (p == start)
			break;

		// Empty lines often have fewer spaces
		long spaces = ::strspn(p, " \t");
		if (p[spaces] ? (spaces != 0) : (remaining && (*text != lendl1)))
			padding = std::min(padding, spaces);

		// Punt to start of next line
		while(remaining && (*text != lendl1))
		{
			text++;
			remaining--;
		}
		if (remaining)
		{
			text++;
			remaining--;
		}
#if OS_LINE_END == OS_CRLF
		if (remaining && (*text == lendl2))
		{
			text++;
			remaining--;
		}
#endif
	}

	sCurrentPrefix = saved_prefix;
	return padding;
}

// Get spaces after the current prefix that belong to the quoted text
const char* CTextEngine::GetPrefixIndent(const char* text, long remaining, const cdstrvect& matches, long& padding)
{
	// Find end of last prefix
	long length = sCurrentPrefix.length();
	long spaces = 0;
	while((spaces < length) && ::strchr(" \t", *(sCurrentPrefix.c_str() + length - spaces - 1)))
		spaces++;

	// > is followed by one space (RFC 3676) - other prefixes may have more in every line
	if (static_cast<long>(::strspn(sCurrentPrefix.c_str(), "> \t")) == length)
		padding = -1;
	else if (padding == -1)
		padding = GetPrefixPadding(text, remaining, matches);

	if (spaces == length)
		return NULL;

	const char* indent = sCurrentPrefix.c_str() + length - spaces;
	if (*(indent - 1) == '>')
		return (*indent == ' ') ? indent + 1 : indent;
	else
		return indent + std::min(padding, spaces);
}

void CTextEngine::AddPrefix(std::ostream& out, const cdstring& prefix, long prefix_length, long num_add, long depth, long& prefixed, const char* indent)
{
	prefixed = 0;

	long total = num_add + depth;
	if (prefix_length && total > 0)
	{
		size_t out_len = prefix.length();
		for(long i = 0; i < total; i++)
		{
			out.write(prefix.c_str(), out_len);
			prefixed += prefix_length;
		}

		// Add space after prefix if it doesn't already end with one
		char c = prefix.c_str()[out_len - 1];
		if ((c != ' ') && (c != '\t'))
		{
			out.put(' ');
			prefixed++;
		}

		if (indent != NULL)
		{
			long indent_length = ::strlen(indent);
			out.write(indent, indent_length);
			prefixed += indent_length + (sSpacesPerTab - 1) * std::count(indent, indent + indent_length, '\t');
		}
	}

	// Keep the previous prefix as it is if there is nothing to replace it with
	else if (!prefix_length && !sCurrentPrefix.empty())
	{
		size_t prev_length = sCurrentPrefix.length();
		out.write(sCurrentPrefix.c_str(), prev_length);
		prefixed += prev_length;

		// Add space after prefix if it doesn't already end with one
		char c = sCurrentPrefix.c_str()[prev_length - 1];
		if ((c != ' ') && (c != '\t'))
		{
			out.put(' ');
			prefixed++;
		}
	}
}

void CTextEngine::RemoveSigDashes(char* text)
{
	char* p = text;
	char* start_dashes = NULL;
	char* start_endlrun = NULL;
	enum ESigDashState
	{
		eSigDash_None = 0,
		eSigDash_Endl,
		eSigDash_Dash1,
		eSigDash_Dash2,
		eSigDash_DashSpace,
		eSigDash_Found
	};
	unsigned long sig_dash_state = eSigDash_None;

	// Scan for last occurrence of sig dashes
	while(*p)
	{
		switch(*p)
		{
		case lendl1:
#if __dest_os == __win32_os
		case lendl2:
#endif
			if (sig_dash_state == eSigDash_DashSpace)
			{
				sig_dash_state++;
				start_dashes = start_endlrun;
			}
			else
			{
				if (sig_dash_state != eSigDash_Endl)
					start_endlrun = p;
				sig_dash_state = eSigDash_Endl;
			}
			break;
		
		case '-':
			if (sig_dash_state == eSigDash_Endl)
				sig_dash_state++;
			else if (sig_dash_state == eSigDash_Dash1)
				sig_dash_state++;
			else
				sig_dash_state = eSigDash_None;
			break;
		case ' ':
			if (sig_dash_state == eSigDash_Dash2)
				sig_dash_state++;
			else
				sig_dash_state = eSigDash_None;
			break;
		default:
			sig_dash_state = eSigDash_None;
			break;
		}
		p++;
	}
	
	// Now terminate string at start of sig dashes if found
	if (start_dashes != NULL)
		*start_dashes = 0;
}

const char* CTextEngine::ReflowLines(const char* text, unsigned long length,
									unsigned long wrap_len, const cdstring& prefix,
									const cdstrvect* recognise)
{
	if (wrap_len == 0)
		wrap_len = 998;

	// Build prefix match list (same as QuoteLines)
	cdstrvect prefix_matches;
	if (recognise)
		prefix_matches = *recognise;
	{
		bool found = false;
		for(cdstrvect::const_iterator iter = prefix_matches.begin();
			(iter != prefix_matches.end()) && !found; iter++)
			found = (*iter == prefix);
		if (!found)
			prefix_matches.push_back(prefix);
	}

	std::ostrstream out;

	const char* p = text;
	long remaining = length;

	// Current paragraph state
	long para_depth = 0;
	cdstring para_prefix;
	cdstring para_content;
	long prev_depth = -1;
	bool first_output = true;

	// Flush a completed paragraph: wrap content and output with prefix
	auto FlushParagraph = [&]()
	{
		if (para_content.empty() && para_depth <= 0)
			return;

		if (!first_output)
			out.write(os_endl, os_endl_len);
		first_output = false;

		if (para_content.empty())
		{
			// Blank quoted line
			if (prefix.empty())
				out.write(para_prefix.c_str(), para_prefix.length());
			for (long d = 0; d < para_depth; d++)
				out.write(prefix.c_str(), prefix.length());
			return;
		}

		if (para_depth <= 0)
		{
			// Depth 0: output as-is
			out.write(para_content.c_str(), para_content.length());
			return;
		}

		// Wrap content allowing for the prefix
		cdstring line_prefix;
		{
			std::ostrstream temp;
			long prefixed = 0;
			sCurrentPrefix = para_prefix;
			AddPrefix(temp, prefix, prefix.length(), 0, para_depth, prefixed);
			temp << std::ends;
			line_prefix.steal(temp.str());
		}
		unsigned long prefix_len = line_prefix.length();
		cdstring wrapped;
		wrapped.steal(const_cast<char*>(WrapLines(para_content, para_content.length(),
													(wrap_len > prefix_len + 20) ? wrap_len - prefix_len : 20, false)));

		// Output with prefix on each line
		const char* s = wrapped;
		while(*s)
		{
			const char* line_end = ::strchr(s, lendl1);
			size_t line_len = line_end ? line_end + os_endl_len - s : ::strlen(s);
			out.write(line_prefix.c_str(), line_prefix.length());
			out.write(s, line_len);
			s += line_len;
		}
	};

	// Process input line by line
	while (remaining > 0)
	{
		// Find end of current line
		long line_len = 0;
		while (line_len < remaining && p[line_len] != lendl1)
			line_len++;

		// Parse quote depth
		const char* content_start = p;
		long content_remaining = line_len;
		long depth = GetPrefixDepth(content_start, content_remaining, prefix_matches);
		cdstring line_quote = sCurrentPrefix;

		// Trim trailing whitespace from content
		long content_len = content_remaining;
		while (content_len > 0 && isspace((unsigned char)content_start[content_len - 1]))
			content_len--;

		bool blank = (content_len == 0);

		// Determine if this line starts a new paragraph
		bool new_para = false;
		if (prev_depth < 0)
			new_para = true;
		else if (blank)
			new_para = true;
		else if (depth == 0 && prev_depth > 0)
			new_para = true;
		else if (depth > 0 && para_depth > 0 && depth != para_depth)
			new_para = true;

		if (new_para)
		{
			FlushParagraph();
			para_content = cdstring::null_str;

			if (blank)
			{
				para_depth = depth > 0 ? depth : para_depth;
				para_prefix = depth > 0 ? line_quote : para_prefix;
				// FlushParagraph will output blank line with prefix
			}
			else if (depth > 0)
			{
				para_depth = depth;
				para_prefix = line_quote;
				para_content.assign(content_start, content_len);
			}
			else
			{
				// Depth-0 line starting a paragraph — look ahead for depth
				long target_depth = para_depth;
				const char* lookahead = p + line_len;
				long look_remaining = remaining - line_len;
				// Skip past line ending
				if (look_remaining > 0 && *lookahead == lendl1)
				{
					lookahead++;
					look_remaining--;
				}
				while (look_remaining > 0)
				{
					long look_line_len = 0;
					while (look_line_len < look_remaining && lookahead[look_line_len] != lendl1)
						look_line_len++;
					const char* look_content = lookahead;
					long look_content_remaining = look_line_len;
					long look_depth = GetPrefixDepth(look_content, look_content_remaining, prefix_matches);
					if (look_depth > 0)
					{
						target_depth = look_depth;
						para_prefix = sCurrentPrefix;
						break;
					}
					// Skip blank lines in lookahead
					bool look_blank = true;
					for (long j = 0; j < look_content_remaining; j++)
					{
						if (!isspace((unsigned char)look_content[j]))
						{
							look_blank = false;
							break;
						}
					}
					if (!look_blank)
						break;
					lookahead += look_line_len;
					look_remaining -= look_line_len;
					if (look_remaining > 0 && *lookahead == lendl1)
					{
						lookahead++;
						look_remaining--;
					}
				}
				para_depth = target_depth > 0 ? target_depth : 0;
				para_content.assign(content_start, content_len);
			}
		}
		else
		{
			// Continue current paragraph
			if (!para_content.empty() && content_len > 0)
				para_content += ' ';
			para_content.append(content_start, content_len);
		}

		prev_depth = depth;

		// Advance past line ending
		p += line_len;
		remaining -= line_len;
		if (remaining > 0 && *p == lendl1)
		{
			p++;
			remaining--;
		}
#if OS_LINE_END == OS_CRLF
		if (remaining > 0 && *p == lendl2)
		{
			p++;
			remaining--;
		}
#endif
	}

	// Flush final paragraph
	FlushParagraph();

	out.write(os_endl, os_endl_len);
	out << std::ends;
	return out.str();
}
