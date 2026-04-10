#include "HTTPRules.hpp"
#include "ft.hpp"
#include <iostream>

bool HTTPRules::isFieldContent(std::string_view str) noexcept
{
	(void)str;
	return true;
}

bool HTTPRules::isRequestLine(std::string_view str) noexcept
{
	const std::size_t first_space_pos = ft::findnth(str, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	const std::size_t second_space_pos = ft::findnth(str, ' ', 1);
	if (second_space_pos == std::string_view::npos) return false;

	std::size_t method_len = first_space_pos;
	std::string_view method = str.substr(0, method_len);
	if (isMethod(method) == false) return false;

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	std::string_view request_target = str.substr(request_target_start, request_target_len);
	if (isRequestTarget(request_target) == false) return false;

	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = str.length() - http_version_start;
	std::string_view http_version = str.substr(http_version_start, http_version_len);
	if (isHTTPVersion(http_version) == false) return false;

	return true;
}

bool HTTPRules::isMethod(std::string_view str) noexcept
{
	return isToken(str);
}

bool HTTPRules::isRequestTarget(std::string_view str) noexcept
{
	return isOriginForm(str);
}

bool HTTPRules::isHTTPVersion(std::string_view str) noexcept
{
	const std::size_t slash_pos = str.find('/');
	if (slash_pos == std::string_view::npos) return false;

	const std::size_t dot_pos = str.find('.', slash_pos + 1);
	if (dot_pos == std::string_view::npos) return false;

	const std::size_t http_name_len = slash_pos;
	const std::string_view http_name = str.substr(0, http_name_len);
	if (isHTTPName(http_name) == false) return false;

	const std::size_t major_digit_start = slash_pos + 1;
	const std::size_t major_digit_len = dot_pos - major_digit_start;
	if (major_digit_len != 1 || isDigit(static_cast<unsigned char>(str[major_digit_start])) == false)
	{
		return false;
	}
	const std::size_t minor_digit_start = dot_pos + 1;
	const std::size_t minor_digit_len = str.length() - minor_digit_start;
	if (minor_digit_len != 1 || isDigit(static_cast<unsigned char>(str[minor_digit_start])) == false)
	{
		return false;
	}
	return true;
}

bool HTTPRules::isOriginForm(std::string_view str) noexcept
{
	const std::size_t question_mark_pos = str.find('?');
	if (question_mark_pos == std::string_view::npos)
	{
		return isAbsolutePath(str);
	}
	else
	{
		std::size_t absolute_path_len = question_mark_pos - 1;
		std::string_view absolute_path = str.substr(0, absolute_path_len);
		if (isAbsolutePath(absolute_path) == false)
		{
			return false;
		}
		std::size_t query_component_pos = question_mark_pos + 1;
		std::string_view query_component = str.substr(query_component_pos);
		return isQuery(query_component);
	}
}

bool HTTPRules::isAbsolutePath(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (std::size_t segment_start = 0; segment_start < str.length(); segment_start += 1)
	{
		if (str[segment_start] != '/')
		{
			return false;
		}
		segment_start += 1;
		std::size_t next_slash = str.find('/', segment_start);
		if (next_slash == std::string_view::npos)
		{
			std::string_view segment = str.substr(segment_start);
			return isSegment(segment);
		}
		else
		{
			std::size_t segment_len = next_slash - segment_start;
			std::string_view segment = str.substr(segment_start, segment_len);
			if (isSegment(segment) == false)
			{
				return false;
			}
			segment_start = next_slash - 1;
		}
	}
	return true;
}

bool HTTPRules::isHTTPName(std::string_view str) noexcept
{
	return str == "HTTP";
}

bool HTTPRules::isQuery(std::string_view str) noexcept
{
	for (std::size_t idx = 0; idx < str.length(); idx += 1)
	{
		if (idx + 2 < str.length() && isPctEncoded(str.substr(idx)))
		{
			idx += 3;
			continue;
		}
		unsigned char chr = static_cast<unsigned char>(str[idx]);
		if (isPcharChar(chr))
		{
			idx += 1;
			continue;
		}
		return false;
	}
	return true;
}

bool HTTPRules::isFragment(std::string_view str) noexcept
{
	return isQuery(str);
}

bool HTTPRules::isSegment(std::string_view str) noexcept
{
	if (str.empty()) return true;

	return isPchar(str);
}

bool HTTPRules::isPchar(std::string_view str) noexcept
{
	if (str.length() > 2 && isPctEncoded(str)) return true;

	return isPcharChar(static_cast<unsigned char>(str.front()));
}

/**
 * Does not check pct-encoded as that requires multiple characters.
 */
bool HTTPRules::isPcharChar(unsigned char chr) noexcept
{
	return isUnreserved(chr) || isSubDelims(chr) || chr == ':' || chr == '@';
}

bool HTTPRules::isChunkedBody(std::string_view str) noexcept
{
	(void)str;
	return true;
}

bool HTTPRules::isChunk(std::string_view str) noexcept
{
	(void)str;
	return true;
}

bool HTTPRules::isChunkSize(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (const unsigned char chr : str)
	{
		if (isXDigit(chr) == false)
		{
			return false;
		}
	}
	return true;
}

bool HTTPRules::isLastChunk(std::string_view str) noexcept
{
	if (str.front() != '0') return false;

	std::size_t idx = 1;
	while (static_cast<unsigned char>(str[idx]) == '0')
	{
		idx += 1;
	}

	const std::size_t chunk_ext_start = idx;
	std::size_t chunk_ext_len = str.find_last_of("\r\n");
	if (chunk_ext_len == std::string_view::npos)
	{
		return false;
	}
	chunk_ext_len -= chunk_ext_start + 1;
	const std::string_view chunk_ext = str.substr(chunk_ext_start, chunk_ext_len);
	if (isChunkExt(chunk_ext) == false) return false;

	return true;
}

bool HTTPRules::isChunkData(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (const unsigned char chr : str)
	{
		if (isOctet(chr) == false)
		{
			return false;
		}
	}
	return true;
}

bool HTTPRules::isChunkExt(std::string_view str) noexcept
{
	if (str.empty()) return true;

	std::size_t idx = 0;
	const std::size_t len = str.length();
	while (idx < len)
	{
		idx = skipBWS(str, idx);
		if (idx == len) return true;

		if (static_cast<unsigned char>(str[idx]) != ';') return false;
		idx += 1;

		idx = skipBWS(str, idx);
		if (idx == len) return false;

		const std::size_t name_ext_start = idx;
		while (idx < len && isTChar(static_cast<unsigned char>(str[idx])))
		{
			idx += 1;
		}
		if (idx == name_ext_start) return false;
		if (idx == len) return true;

		idx = skipBWS(str, idx);

		unsigned char chr = static_cast<unsigned char>(str[idx]);
		if (chr == '=')
		{
			idx += 1;

			idx = skipBWS(str, idx);
			if (idx == len) return false;

			const std::size_t val_ext_start = idx;
			std::size_t val_ext_len;
			if (static_cast<unsigned char>(str[idx]) == '"')
			{
				std::size_t closed_quote_pos = val_ext_start + 1;
				while (closed_quote_pos < len)
				{
					const unsigned char quoted_chr = static_cast<unsigned char>(str[closed_quote_pos]);
					const unsigned char prev_chr = static_cast<unsigned char>(str[closed_quote_pos - 1]);
					if (quoted_chr == '"' && prev_chr != '\\')
					{
						val_ext_len = closed_quote_pos - val_ext_start + 1;
						break;
					}
					closed_quote_pos += 1;
				}
				if (closed_quote_pos == len) return false;
			}
			else
			{
				const std::size_t semicolon_pos = str.find(';', val_ext_start);
				if (semicolon_pos == std::string_view::npos)
				{
					val_ext_len = len - val_ext_start;
				}
				else
				{
					val_ext_len = semicolon_pos - val_ext_start;
				}
			}
			const std::string_view val_ext = str.substr(val_ext_start, val_ext_len);
			const std::string_view val_ext_trimmed = trimBWS(val_ext);
			if (isChunkExtVal(val_ext_trimmed) == false) return false;
			idx += val_ext_len;
		}
	}
	return true;
}

bool HTTPRules::isChunkExtName(std::string_view str) noexcept
{
	return isToken(str);
}

bool HTTPRules::isChunkExtVal(std::string_view str) noexcept
{
	return isToken(str) || isQuotedString(str);
}

bool HTTPRules::isQuotedString(std::string_view str) noexcept
{
	if (str.length() < 2) return false;

	const unsigned char chr_front = static_cast<unsigned char>(str.front());
	const unsigned char chr_back = static_cast<unsigned char>(str.back());
	if (chr_front != '"' || chr_back != '"') return false;

	std::string_view quoted_str = str.substr(1, str.length() - 2);
	std::size_t idx = 0;
	std::size_t len = quoted_str.length();
	while (idx < len)
	{
		const unsigned char chr = static_cast<unsigned char>(quoted_str[idx]);

		if (chr == '\\')
		{
			if (idx + 1 >= len) return false;

			const unsigned char escaped_chr = static_cast<unsigned char>(quoted_str[idx + 1]);
			if ((escaped_chr == '\t' || escaped_chr == ' ' || isVChar(escaped_chr) || isOBS(escaped_chr)) == false)
			{
				return false;
			}
			idx += 2;
		}
		else
		{
			if (isQDText(chr) == false)
			{
				return false;
			}
			idx += 1;
		}
	}
	return true;
}

bool HTTPRules::isQDText(unsigned char chr) noexcept
{
	return chr == '\t' || chr == ' ' || chr == 0x21
		|| (chr >= 0x23 && chr <= 0x5B) || (chr >= 0x5D && chr <= 0x7E)
		|| isOBS(chr);
}

bool HTTPRules::isQuotedPair(std::string_view str) noexcept
{
	if (str.length() < 2) return false;

	const unsigned char chr0 = static_cast<unsigned char>(str[0]);
	const unsigned char chr1 = static_cast<unsigned char>(str[1]);
	return chr0 == '\\' && (chr1 == '\t' || chr1 == ' ' || isVChar(chr1) || isOBS(chr1));
}

bool HTTPRules::isToken(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (const unsigned char chr : str)
	{
		if (isTChar(chr) == false)
		{
			return false;
		}
	}
	return true;
}

bool HTTPRules::isVChar(unsigned char chr) noexcept
{
	return chr >= 0x21 && chr <= 0x7E;
}

bool HTTPRules::isTChar(unsigned char chr) noexcept
{
	return chr == '!' || chr == '#' || chr == '$' || chr == '%'
		|| chr == '&' || chr == '\'' || chr == '*' || chr == '+'
		|| chr == '-' || chr == '.' || chr == '^' || chr == '_'
		|| chr == '`' || chr == '|' || chr == '~' || chr == '#'
		|| isAlpha(chr) || isdigit(chr);
}

bool HTTPRules::isPctEncoded(std::string_view str) noexcept
{
	if (str.length() < 3) return false;

	const unsigned char chr0 = static_cast<unsigned char>(str[0]);
	const unsigned char chr1 = static_cast<unsigned char>(str[1]);
	const unsigned char chr2 = static_cast<unsigned char>(str[2]);
	return chr0 == '%' && isXDigit(chr1) && isXDigit(chr2);
}

bool HTTPRules::isUnreserved(unsigned char chr) noexcept
{
	return isAlpha(chr) || isDigit(chr)
		|| chr == '-' || chr == '.' || chr == '_' || chr == '~';
}

bool HTTPRules::isReserved(unsigned char chr) noexcept
{
	return isGenDelims(chr) || isSubDelims(chr);
}

bool HTTPRules::isGenDelims(unsigned char chr) noexcept
{
	return chr == ':' || chr == '/' || chr == '?' || chr == '#'
		|| chr == '[' || chr == ']' || chr == '@';
}

bool HTTPRules::isSubDelims(unsigned char chr) noexcept
{
	return chr == '!' || chr == '$' || chr == '&' || chr == '\''
		|| chr == '(' || chr == ')' || chr == '*' || chr == '+'
		|| chr == ',' || chr == ';' || chr == '=';
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

bool HTTPRules::isOctet(unsigned char chr) noexcept
{
	return chr >= 0x00 && chr <= 0xFF;
}

bool HTTPRules::isOBS(unsigned char chr) noexcept
{
	return chr >= 0x80 && chr <= 0xFF;
}

#pragma GCC diagnostic pop

bool HTTPRules::isAlpha(unsigned char chr) noexcept
{
	return (chr >= 'A' && chr <= 'Z') || (chr >= 'a' && chr <= 'z');
}

bool HTTPRules::isDigit(unsigned char chr) noexcept
{
	return chr >= '0' && chr <= '9';
}

bool HTTPRules::isXDigit(unsigned char chr) noexcept
{
	return isDigit(chr) || (chr >= 'A' && chr <= 'F') || (chr >= 'a' && chr <= 'f');
}

bool HTTPRules::isOWS(std::string_view str) noexcept
{
	if (str.empty()) return true;

	const unsigned char chr = static_cast<unsigned char>(str.front());
	return chr == ' ' || chr == '\t';
}

bool HTTPRules::isRWS(std::string_view str) noexcept
{
	if (str.empty()) return false;

	return isOWS(str);
}

bool HTTPRules::isBWS(std::string_view str) noexcept
{
	return isOWS(str);
}

std::string_view HTTPRules::trimBWS(std::string_view str) noexcept
{
	std::size_t first = str.find_first_not_of(" \t");
	if (first == std::string_view::npos)
	{
		return std::string_view{};
	}
	std::size_t last = str.find_last_not_of(" \t");
	return str.substr(first, last - first + 1);
}

std::size_t HTTPRules::skipBWS(std::string_view str, std::size_t idx) noexcept
{
	while (idx < str.length())
	{
		const unsigned char chr = static_cast<unsigned char>(str[idx]);
		if (chr != ' ' && chr != '\t') break;
		idx += 1;
	}
	return idx;
}