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

	// Loop while waiting for line break or exceed of wrap length
	while(true)
	{
		if (remaining - count == 0)
		{
			// Output remainder of entire text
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
				if ((count == 3) &&
					(text[0] == '-') &&
					(text[1] == '-') &&
					(text[2] == ' '))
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
		}
		
		// Now allow lines without spaces upto 500 characters long to prevent wrapping
		// of long URLs
		else if ((((unsigned long)count >= wrap_len) && (lastSpace > 0)) || (count > 500))
		{
			// Output upto last space
			if (lastSpace > 0)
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

				// RFC 3676: Add trailing space(s) to mark line as flowed
				if (flowed)
				{
					out.put(' ');
					if (delsp)
						out.put(' ');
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
	bool crlf_run = false;
	bool rewrap = false;
	bool add_space = false;
	bool last_line_flowed = false;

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
				bool is_sig_dash = (count == 3) &&
					(text[0] == '-') && (text[1] == '-') && (text[2] == ' ');
				last_line_flowed = original_flowed && (count > 0) &&
					(text[count - 1] == ' ') && !is_sig_dash;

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
			prefix_depth = GetPrefixDepth(text, remaining, prefix_matches);

			if (!remaining)
				break;

			// Check distance between last CRLF and this and force rewrap off if it might be end of para
			if ((unsigned long)(lastCRLF - remaining) < wrap_len - 10)
				rewrap = false;
			lastCRLF = remaining;

			// Check current prefix depth against last prefix depth
			// For original flowed text, join consecutive flowed lines at same depth
			if ((prefix_depth != last_prefix_depth) ||
				(!rewrap && !last_line_flowed))
			{
				// Output line end if not first line
				if (!first)
					out.write(os_endl, os_endl_len);
				partial_line = 0;
				rewrap = false;

				// Update last depth
				last_prefix_depth = prefix_depth;

				// Add prefix + 1
				AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed);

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
					AddPrefix(out, prefix, prefix_length, 1, prefix_depth, prefixed);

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
	{
		char* copy = new char[length + 1];
		::memcpy(copy, text, length);
		copy[length] = 0;
		return copy;
	}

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

void CTextEngine::AddPrefix(std::ostream& out, const cdstring& prefix, long prefix_length, long num_add, long depth, long& prefixed)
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

		// Build prefix string for this depth
		cdstring full_prefix;
		for (long d = 0; d < para_depth; d++)
			full_prefix += prefix;

		long pfx_len = full_prefix.length();
		bool need_space = pfx_len > 0 &&
			full_prefix[(unsigned long)(pfx_len - 1)] != ' ' &&
			full_prefix[(unsigned long)(pfx_len - 1)] != '\t';
		long pfx_display = pfx_len + (need_space ? 1 : 0);

		long effective_wrap = wrap_len - pfx_display;
		if (effective_wrap < 20)
			effective_wrap = 20;

		// Word-wrap content and output with prefix on each line
		const char* s = para_content.c_str();
		long content_left = para_content.length();

		while (content_left > 0)
		{
			// Output prefix
			out.write(full_prefix.c_str(), pfx_len);
			if (need_space)
				out.put(' ');

			if (content_left <= effective_wrap)
			{
				out.write(s, content_left);
				content_left = 0;
			}
			else
			{
				// Find last space before wrap point
				long wrap_at = effective_wrap;
				while (wrap_at > 0 && s[wrap_at] != ' ' && s[wrap_at] != '\t')
					wrap_at--;

				if (wrap_at == 0)
					wrap_at = effective_wrap;

				// Strip trailing whitespace
				long out_len = wrap_at;
				while (out_len > 0 && isspace((unsigned char)s[out_len - 1]))
					out_len--;

				out.write(s, out_len);
				out.write(os_endl, os_endl_len);

				// Skip whitespace at wrap point
				while (wrap_at < content_left &&
					   (s[wrap_at] == ' ' || s[wrap_at] == '\t'))
					wrap_at++;

				s += wrap_at;
				content_left -= wrap_at;
			}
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
				// FlushParagraph will output blank line with prefix
			}
			else if (depth > 0)
			{
				para_depth = depth;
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
