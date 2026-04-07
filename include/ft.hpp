#ifndef FT_HPP
# define FT_HPP

# include <cstdint>
# include <string_view>

namespace ft
{
	/**
	 * @brief 0-based indexing to find the `nth` match of `needle` in `haystack`.
	 */
	std::size_t findnth(std::string_view haystack, char needle, std::size_t nth);

	/**
	 * @brief 0-based indexing to find the `nth` match of `needle` in `haystack`.
	 */
	std::size_t findnth(std::string_view haystack, std::string_view needle, std::size_t nth);
}

#endif /* FT_HPP */