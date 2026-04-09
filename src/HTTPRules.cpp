#include "HTTPRules.hpp"
#include <iostream>

constexpr bool HTTPRules::isFieldContent(std::string_view str) noexcept
{
	(void)str;
	return true;
}

constexpr bool HTTPRules::isRequestLine(std::string_view str) noexcept
{
	return true;
}

constexpr bool HTTPRules::isMethod(std::string_view str) noexcept
{
	return isToken(str);
}

constexpr bool HTTPRules::isRequestTarget(std::string_view str) noexcept
{

}

constexpr bool HTTPRules::isHTTPVersion(std::string_view str) noexcept
{

}

constexpr bool HTTPRules::isOriginForm(std::string_view str) noexcept
{
	std::size_t question_mark = str.find('?');
	if (question_mark == std::string_view::npos)
	{
		return isAbsolutePath(str);
	}
	else
	{
		std::size_t str_absolute_path_len = question_mark - 1;
		std::string_view str_absolute_path = str.substr(0, str_absolute_path_len);
		if (isAbsolutePath(str_absolute_path) == false)
		{
			return false;
		}
		std::string_view str_query_component = str.substr(question_mark);
		return isQuery(str_query_component);
	}
}

constexpr bool HTTPRules::isAbsolutePath(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (std::size_t segment_start = 0; segment_start < str.length(); segment_start += 1)
	{
		if (str[segment_start] != '/')
		{
			return false;
		}
		segment_start += 1;
		std::size_t next_slash = str.find('/');
		if (next_slash == std::string_view::npos)
		{
			std::string_view str_segment = str.substr(segment_start);
			if (isSegment(str_segment) == false)
			{
				return false;
			}
		}
		else
		{
			std::size_t segment_len = next_slash - segment_start;
			std::string_view str_segment = str.substr(segment_start, segment_len);
			if (isSegment(str_segment) == false)
			{
				return false;
			}
			segment_start = next_slash;
		}
	}
	return true;
}

constexpr bool HTTPRules::isQuery(std::string_view str) noexcept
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

constexpr bool HTTPRules::isFragment(std::string_view str) noexcept
{
	return isQuery(str);
}

constexpr bool HTTPRules::isSegment(std::string_view str) noexcept
{
	if (str.empty()) return true;

	return isPchar(str);
}

constexpr bool HTTPRules::isPchar(std::string_view str, std::size_t pos) noexcept
{
	if (pos >= str.length()) return false;

	if (pos + 2 < str.length() && isPctEncoded(str)) return true;

	return isPcharChar(static_cast<unsigned char>(str[pos]));
}

/**
 * Does not check pct-encoded as that requires multiple characters.
 */
constexpr bool HTTPRules::isPcharChar(unsigned char chr) noexcept
{
	return isUnreserved(chr) || isSubDelims(chr) || chr == ':' || chr == '@';
}

constexpr bool HTTPRules::isToken(std::string_view str) noexcept
{
	if (str.empty()) return false;

	for (unsigned char chr : str)
	{
		if (isTChar(chr) == false)
		{
			return false;
		}
	}
	return true;
}

constexpr bool HTTPRules::isVChar(unsigned char chr) noexcept
{
	return chr >= 0x21 && chr <= 0x7E;
}

constexpr bool HTTPRules::isTChar(unsigned char chr) noexcept
{
	return chr == '!' || chr == '#' || chr == '$' || chr == '%'
		|| chr == '&' || chr == '\'' || chr == '*' || chr == '+'
		|| chr == '-' || chr == '.' || chr == '^' || chr == '_'
		|| chr == '`' || chr == '|' || chr == '~' || chr == '#'
		|| isAlpha(chr) || isdigit(chr);
}

constexpr bool HTTPRules::isPctEncoded(std::string_view str) noexcept
{
	if (str.length() < 3) return false;
	return str.front() == '%' && isXDigit(str[1]) && isXDigit(str[2]);
}

constexpr bool HTTPRules::isUnreserved(unsigned char chr) noexcept
{
	return isAlpha(chr) || isDigit(chr)
		|| chr == '-' || chr == '.' || chr == '_' || chr == '~';
}

constexpr bool HTTPRules::isReserved(unsigned char chr) noexcept
{
	return isGenDelims(chr) || isSubDelims(chr);
}

constexpr bool HTTPRules::isGenDelims(unsigned char chr) noexcept
{
	return chr == ':' || chr == '/' || chr == '?' || chr == '#'
		|| chr == '[' || chr == ']' || chr == '@';
}

constexpr bool HTTPRules::isSubDelims(unsigned char chr) noexcept
{
	return chr == '!' || chr == '$' || chr == '&' || chr == '\''
		|| chr == '(' || chr == ')' || chr == '*' || chr == '+'
		|| chr == ',' || chr == ';' || chr == '=';
}

constexpr bool HTTPRules::isOWS(unsigned char chr) noexcept
{
	return chr == ' ' || chr == '\t';
}

constexpr bool HTTPRules::isRWS(std::string_view str) noexcept
{
	if (str.empty()) return false;

	return isOWS(static_cast<unsigned char>(str.front()));
}

constexpr bool HTTPRules::isBWS(unsigned char chr) noexcept
{
	return isOWS(chr);
}

constexpr bool HTTPRules::isAlpha(unsigned char chr) noexcept
{
	return (chr >= 'A' && chr <= 'Z') || (chr >= 'a' && chr <= 'z');
}

constexpr bool HTTPRules::isDigit(unsigned char chr) noexcept
{
	return chr >= '0' && chr <= '9';
}

constexpr bool HTTPRules::isXDigit(unsigned char chr) noexcept
{
	return isDigit(chr) || (chr >= 'A' && chr <= 'F') || (chr >= 'a' && chr <= 'f');
}
