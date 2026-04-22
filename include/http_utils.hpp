#ifndef HTTP_UTILS_HPP
# define HTTP_UTILS_HPP

# include "enum_utils.hpp"
# include "ft.hpp"
# include <unordered_map>
# include <unordered_set>
# include <algorithm>

namespace http
{
	using namespace std::string_view_literals;

	inline const std::unordered_map<std::string_view, EMethod> supported_methods =
	{
		{"GET"sv, EMethod::GET},
		{"HEAD"sv, EMethod::HEAD},
		{"POST"sv, EMethod::POST},
		{"DELETE"sv, EMethod::DELETE},
	};

	inline const std::unordered_set unsupported_methods =
	{
		"PUT"sv,
		"CONNECT"sv,
		"OPTIONS"sv,
		"TRACE"sv,
		"PATCH"sv,
	};

	inline const std::unordered_set required_fields =
	{
		"Host"sv,
		// "Content-Type"sv,
		// "User-Agent"sv,
	};

	inline const std::unordered_set supported_http_versions =
	{
		"HTTP/1.1"sv,
	};

	inline const std::unordered_set supported_content_types =
	{
		"text/html"sv,
		"text/plain"sv,
		"text/css"sv,
		"text/csv"sv,
		"text/javascript"sv,
		"text/markdown"sv,
	};

	inline const std::unordered_set unique_fields =
	{
		"Host"sv,
		"Content-Type"sv,
		"Content-Length"sv,
		"Authorization"sv,
		"Transfer-Encoding"sv,
	};

	inline bool ciEqual(std::string_view lhs, std::string_view rhs) noexcept
	{
		return std::ranges::equal(lhs, rhs,
		[](const char a, const char b)
		{
			return ft::tolower(static_cast<unsigned char>(a)) ==
					ft::tolower(static_cast<unsigned char>(b));
		});
	};
}

#endif /* HTTP_UTILS_HPP */