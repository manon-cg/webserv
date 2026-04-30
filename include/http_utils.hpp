#ifndef HTTP_UTILS_HPP
# define HTTP_UTILS_HPP

# include "enum_utils.hpp"
# include "ft.hpp"
# include <unordered_map>
# include <unordered_set>
# include <algorithm>
# include <ctime>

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

	inline const std::unordered_set supported_status_codes =
	{
		"200"sv,
		"201"sv,
		"400"sv,
		"401"sv,
		"403"sv,
		"404"sv,
		"405"sv,
		"408"sv,
		"413"sv,
		"414"sv,
		"415"sv,
		"418"sv,
		"431"sv,
		"500"sv,
		"501"sv,
		"505"sv,
	};

	inline const std::unordered_set<std::string_view,
									ft::CaseInsensitiveHash,
									ft::CaseInsensitiveEqual> meta_variable_names =
	{
		"AUTH_TYPE"sv,
		"CONTENT_LENGTH"sv,
		"CONTENT_TYPE"sv,
		"GATEWAY_INTERFACE"sv,
		"PATH_INFO"sv,
		"PATH_TRANSLATED"sv,
		"QUERY_STRING"sv,
		"REMOTE_ADDR"sv,
		"REMOTE_HOST"sv,
		"REMOTE_IDENT"sv,
		"REMOTE_USER"sv,
		"REQUEST_METHOD"sv,
		"SCRIPT_NAME"sv,
		"SERVER_NAME"sv,
		"SERVER_PORT"sv,
		"SERVER_PROTOCOL"sv,
		"SERVER_SOFTWARE"sv,
	};

	inline std::string generateIMFFixdate()
	{
		std::time_t time = std::time(nullptr);
		std::string time_string = "Www, Dd Mmm Yyyy Hh:Mm:Ss GMT";
		std::strftime(time_string.data(), time_string.size(),
					"%a, %d %b %Y %H:%M:%S GMT", std::gmtime(&time));
		return time_string;
	}
}

#endif /* HTTP_UTILS_HPP */