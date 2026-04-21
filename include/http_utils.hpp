#ifndef HTTP_UTILS_HPP
# define HTTP_UTILS_HPP

#include "enum_utils.hpp"
# include <unordered_map>
# include <unordered_set>
# include <array>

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
}

#endif /* HTTP_UTILS_HPP */