#include "HTTPRules.hpp"
#include <iostream>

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

constexpr bool HTTPRules::isValidFieldContent(std::string_view str) noexcept
{
	(void)str;
	return true;
}

static constexpr bool isValidRequestLine(std::string_view str) noexcept
{
	return true;
}
