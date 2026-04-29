#include "ft.hpp"
#include <vector>

namespace ft
{
	std::size_t findnth(std::string_view haystack, char needle, std::size_t nth)
	{
		if (nth == 0) return haystack.find(needle);

		std::size_t pos = 0;
		std::size_t cnt = 0;

		while (cnt <= nth)
		{
			pos = haystack.find(needle, pos);
			if (pos == std::string_view::npos)
				return std::string_view::npos;
			pos += 1;
			cnt += 1;
		}
		return pos;
	}

	std::size_t findnth(std::string_view haystack, std::string_view needle, std::size_t nth)
	{
		if (needle.empty()) return std::string_view::npos;
		if (nth == 0) return haystack.find(needle);

		std::size_t pos = 0;
		std::size_t cnt = 0;

		while (cnt <= nth)
		{
			pos = haystack.find(needle, pos);
			if (pos == std::string_view::npos)
				return std::string_view::npos;

			pos += needle.length();
			cnt += 1;
		}
		return pos;
	}

	std::size_t findrnth(std::string_view haystack, char needle, std::size_t nth)
	{
		std::vector<std::size_t> needle_vec;
		std::size_t pos = 0;

		while (pos <= haystack.length())
		{
			pos = haystack.find(needle, pos);
			if (pos == std::string_view::npos)
			{
				break;
			}
			else
			{
				needle_vec.insert(needle_vec.begin(), pos);
			}
			pos += 1;
		}

		if (nth >= needle_vec.size())
		{
			return std::string_view::npos;
		}

		return needle_vec.at(nth);
	}

	std::size_t findrnth(std::string_view haystack, std::string_view needle, std::size_t nth)
	{
		if (needle.empty()) return std::string_view::npos;

		std::vector<std::size_t> needle_vec;
		std::size_t pos = 0;

		while (pos <= haystack.length())
		{
			pos = haystack.find(needle, pos);
			if (pos == std::string_view::npos)
			{
				break;
			}
			else
			{
				needle_vec.insert(needle_vec.begin(), pos);
			}
			pos += needle.length();
		}

		if (nth >= needle_vec.size())
		{
			return std::string_view::npos;
		}

		return needle_vec.at(nth);
	}

	int tolower(int chr)
	{
		if (chr >= 'A' && chr <= 'Z')
		{
			chr += 32;
		}
		return chr;
	}

	std::size_t countOccurrences(std::string_view haystack, std::string_view needle)
	{
		std::size_t idx = 0;
		std::size_t count = 0;

		while ((idx = haystack.find(needle, idx)) != std::string_view::npos)
		{
			count += 1;
			idx += needle.length();
		}

		return count;
	}
}