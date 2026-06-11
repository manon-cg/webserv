#ifndef FT_HPP
#define FT_HPP

#include <cstdint>
#include <string_view>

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

	/**
	 * @brief 0-based indexing to find the `nth` match of `needle` in `haystack` starting from the end.
	 */
	std::size_t findrnth(std::string_view haystack, char needle, std::size_t nth);

	/**
	 * @brief 0-based indexing to find the `nth` match of `needle` in `haystack` starting from the end.
	 */
	std::size_t findrnth(std::string_view haystack, std::string_view needle, std::size_t nth);

	/**
	 * @brief Converts the character to lowercase. Ignoring locale.
	 */
	int tolower(int chr);

	/**
	 * @brief Converts the character to uppercase. Ignoring locale.
	 */
	int toupper(int chr);

	/**
	 * @brief Count the amount of `needle` found in `haystack`.
	 */
	std::size_t countOccurrences(std::string_view haystack, std::string_view needle);

	/**
	 * @brief Replace every instance of `search` with `replace` in `str`.
	 */
	void strreplace(std::string& str, std::string_view search, std::string_view replace);

	/**
	 * @brief Case insensitive string comparsisons
	 */
	bool ciEqual(std::string_view lhs, std::string_view rhs) noexcept;

	/**
	 * @brief Returns the file extension found in `sv`.
	 */
	std::string getFileExtension(std::string_view sv);

	/**
	 * @brief Returns a random string of length 'size'.
	 */
	std::string generateString(unsigned int size);

	/**
	 * @brief Cuts starting and trailing delimiters off `sv`.
	 */
	std::string_view trim(std::string_view sv, std::string_view delimiters) noexcept;

	/**
	 * @brief Frees each array item.
	 */
	void freeArrayContent(char** array);

	/**
	 * @brief Print current working directory for debugging.
	 */
	void printCwd();

	struct CaseInsensitiveHash
	{
			std::size_t operator()(std::string_view str) const;
	};

	struct CaseInsensitiveEqual
	{
			bool operator()(std::string_view lhs, std::string_view rhs) const;
	};
} // namespace ft

#endif /* FT_HPP */