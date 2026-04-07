#ifndef FT_HPP
# define FT_HPP

# include <cstdint>
# include <string_view>

namespace ft
{
	std::size_t findnth(std::string_view haystack, char needle, std::size_t nth);
	std::size_t findnth(std::string_view haystack, std::string_view needle, std::size_t nth);
}

#endif /* FT_HPP */