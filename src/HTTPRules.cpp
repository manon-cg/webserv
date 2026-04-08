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

constexpr bool HTTPRules::isValidFieldContent(std::string_view str) noexcept
{
	(void)str;
	return true;
}
