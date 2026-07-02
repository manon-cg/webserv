#include "ft.hpp"
#include "http_utils.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <unistd.h> // for getcwd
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
			if (pos == std::string_view::npos) return std::string_view::npos;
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
			if (pos == std::string_view::npos) return std::string_view::npos;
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

	int toupper(int chr)
	{
		if (chr >= 'a' && chr <= 'z')
		{
			chr -= 32;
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

	void strreplace(std::string& str, std::string_view search, std::string_view replace)
	{
		if (search.empty()) return;

		std::size_t start_pos = 0;
		while ((start_pos = str.find(search, start_pos)) != std::string::npos)
		{
			str.replace(start_pos, search.length(), replace);
			start_pos += search.length();
		}
	}

	bool ciEqual(std::string_view lhs, std::string_view rhs) noexcept
	{
		return std::ranges::equal(lhs,
								  rhs,
								  [](const char a, const char b)
								  {
									  return ft::tolower(static_cast<unsigned char>(a))
										  == ft::tolower(static_cast<unsigned char>(b));
								  });
	};

	std::size_t ciFind(std::string_view haystack, std::string_view needle) noexcept
	{
		const char* pos = std::search(haystack.begin(),
									  haystack.end(),
									  needle.begin(),
									  needle.end(),
									  [](const char a, const char b)
									  {
										  return ft::tolower(static_cast<unsigned char>(a))
											  == ft::tolower(static_cast<unsigned char>(b));
									  });

		if (pos == haystack.end())
		{
			return std::string_view::npos;
		}
		return std::distance(haystack.begin(), pos);
	}

	std::string getFileExtension(std::string_view sv)
	{
		const std::size_t dot_pos = sv.find_last_of('.');
		if (dot_pos == std::string_view::npos) return {};

		std::string post_dot = std::string(sv.substr(dot_pos));
		// beyond the extension there could be extra PATH_INFO to be removed
		const std::size_t slash_pos = post_dot.find_first_of('/');
		if (slash_pos == std::string_view::npos) return post_dot;
		return std::string(post_dot.substr(0, slash_pos));
	}

	const std::string generateUUID() noexcept
	{
		static std::random_device rd;
		static std::mt19937_64 gen(rd());
		static std::uniform_int_distribution<> dis(0, 15);

		std::stringstream ss;
		ss << std::hex;
		for (std::size_t idx = 0; idx < 8; idx += 1)
		{
			ss << dis(gen);
		}
		ss << '-';
		for (std::size_t idx = 0; idx < 4; idx += 1)
		{
			ss << dis(gen);
		}
		ss << '-';
		for (std::size_t idx = 0; idx < 4; idx += 1)
		{
			ss << dis(gen);
		}
		ss << '-';
		for (std::size_t idx = 0; idx < 4; idx += 1)
		{
			ss << dis(gen);
		}
		ss << '-';
		for (std::size_t idx = 0; idx < 12; idx += 1)
		{
			ss << dis(gen);
		}
		return ss.str();
	}

	std::string_view trim(std::string_view sv, std::string_view delimiters) noexcept
	{
		const std::size_t first = sv.find_first_not_of(delimiters);
		if (first == std::string_view::npos)
		{
			return std::string_view{};
		}
		const std::size_t last = sv.find_last_not_of(delimiters);
		return sv.substr(first, last - first + 1);
	}

	/** Frees all items in an array. */
	void freeArrayContent(char** array)
	{
		if (!array) return;
		for (int i = 0; array[i] != NULL; i++) ::free(array[i]);
	}

	std::size_t CaseInsensitiveHash::operator()(std::string_view str) const
	{
		static constexpr std::size_t GOLDEN_RATIO = 0x9e3779b1;
		std::size_t hash = 0;
		for (const char chr : str)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			hash ^= std::hash<unsigned char>{}(ft::tolower(uchr)) + GOLDEN_RATIO + (hash << 6) + (hash >> 2);
		}
		return hash;
	}

	bool CaseInsensitiveEqual::operator()(std::string_view lhs, std::string_view rhs) const
	{
		return ciEqual(lhs, rhs);
	}

	/** Creates a HTML page containing the status code and message, to be used
	 * as the body for a response.
	 */
	std::string buildGenericErrorPage(EHTTPStatusCode e_status_code, std::string extra_body)
	{
		std::string page_content = "<!DOCTYPE html>\n<html>\n<body>\n<h1>";
		page_content += toString(e_status_code);
		page_content += "</h1>\n";
		if (extra_body != "") page_content += "<p>" + extra_body + "</p>\n";
		page_content += "<img src=\"https://http.cat/";
		page_content += std::to_string((int)e_status_code);
		page_content += ".jpg\" alt=\"http.cat status photo\" width=\"750\" height=\"600\">";
		page_content += "</body>\n</html>\n";
		// logger::debug("\n", page_content);
		return page_content;
	}

	/** Returns content type based on extension. Returns invalid
	 * if not in map. */
	std::optional<std::string> getContentTypeFromExtension(std::string_view extension)
	{
		auto it = http::extension_to_mime_map.find(ft::getFileExtension(extension));
		if (it != http::extension_to_mime_map.end()) return std::string(it->second);
		return std::nullopt;
	}

	/** For debugging. */
	void printCwd()
	{
		char buffer[1024];
		if (::getcwd(buffer, 1024) != NULL)
		{
			std::cerr << "Current working directory: " << buffer << "\n";
		}
		else
		{
			std::cerr << "Error getting current working directory"
					  << "\n";
		}
	}

	const std::string getRaw(std::string_view str) noexcept
	{
		std::string new_str;
		for (char chr : str)
		{
			switch (chr)
			{
				case 7: new_str.append("\\a"); break;
				case 8: new_str.append("\\b"); break;
				case 9: new_str.append("\\t"); break;
				case 10: new_str.append("\\n"); break;
				case 11: new_str.append("\\v"); break;
				case 12: new_str.append("\\f"); break;
				case 13: new_str.append("\\r"); break;
				default: new_str.push_back(chr); break;
			}
		}
		return new_str;
	}

	void printRaw(std::string_view str) noexcept
	{
		for (std::size_t idx = 0; idx < str.size(); idx += 1)
		{
			if (idx + 1 < str.size() && str.at(idx) == '\\' && str.at(idx + 1) == 'n')
			{
				std::cout << str.at(idx) << str.at(idx + 1) << '\n';
				idx += 1;
			}
			else
			{
				std::cout << str.at(idx);
			}
		}
		std::cout << "\n";
	}
} // namespace ft