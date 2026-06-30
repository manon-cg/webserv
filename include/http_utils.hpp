#ifndef HTTP_UTILS_HPP
#define HTTP_UTILS_HPP

#include "HTTPRules.hpp"
#include "enum_utils.hpp"
#include "ft.hpp"
#include "logger.hpp"
#include <algorithm>
#include <charconv>
#include <ctime>
#include <unordered_map>
#include <unordered_set>

namespace http
{
	using namespace std::string_view_literals;

	// clang-format off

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
		"image/png"sv,
		"image/jpeg"sv,
		"image/vnd.microsoft.icon"sv,
		"application/pdf"sv,
		"application/x-www-form-urlencoded"sv,
		"multipart/form-data"sv,
		"application/octet-stream"sv,
		"test/file"sv,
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
		"301"sv,
		"302"sv,
		"307"sv,
		"308"sv,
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

	inline const std::unordered_set error_status_codes =
	{
		EHTTPStatusCode::BAD_REQUEST,
		EHTTPStatusCode::UNAUTHORIZED,
		EHTTPStatusCode::FORBIDDEN,
		EHTTPStatusCode::NOT_FOUND,
		EHTTPStatusCode::METHOD_NOT_ALLOWED,
		EHTTPStatusCode::REQUEST_TIMEOUT,
		EHTTPStatusCode::CONTENT_TOO_LARGE,
		EHTTPStatusCode::URI_TOO_LONG,
		EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE,
		EHTTPStatusCode::IM_A_TEAPOT,
		EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE,
		EHTTPStatusCode::INTERNAL_SERVER_ERROR,
		EHTTPStatusCode::NOT_IMPLEMENTED,
		EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED,
		EHTTPStatusCode::MOVED_PERMANENTLY,
		EHTTPStatusCode::FOUND,
		EHTTPStatusCode::TEMPORARY_REDIRECT,
		EHTTPStatusCode::PERMANENT_REDIRECT,
	};

	inline const std::unordered_set meta_variable_names =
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

	inline const std::unordered_map<std::string_view, std::string_view> hardcoded_meta_values =
	{
		{"GATEWAY_INTERFACE"sv, "CGI/1.1"sv},
		{"SERVER_PROTOCOL"sv, "HTTP/1.1"sv},
		{"SERVER_SOFTWARE"sv, "Webserv/1.0"sv},
	};

	inline const std::unordered_set config_meta_values =
	{
		"PATH_INFO"sv,
		"PATH_TRANSLATED"sv,
		"SERVER_NAME"sv,
		"SERVER_PORT"sv,
	};

	inline const std::unordered_set request_meta_values =
	{
		"REQUEST_METHOD"sv,
		"QUERY_STRING"sv,
		"SCRIPT_NAME"sv,
		"CONTENT_TYPE"sv,
		"CONTENT_LENGTH"sv,
	};

	inline const std::unordered_set network_meta_values =
	{
		"REMOTE_ADDR"sv,
		"REMOTE_HOST"sv,
	};

	inline const std::unordered_set unsupported_meta_values =
	{
		"AUTH_TYPE"sv,
		"REMOTE_IDENT"sv,
		"REMOTE_USER"sv,
	};

	inline const std::unordered_set supported_cgi_extensions =
	{
		".py"sv,
		".php"sv,
	};

	inline const std::unordered_map<std::string_view, std::string_view> mime_to_extension_map =
	{
		{"text/html"sv, ".html"sv},
		{"text/htm"sv, ".htm"sv},
		{"image/png"sv, ".png"sv},
		{"image/jpeg"sv, ".jpg"sv},
		{"image/vnd.microsoft.icon"sv, ".ico"sv},
		{"application/pdf"sv, ".pdf"sv},
		{"text/plain"sv, ".txt"sv},
		{"test/file"sv, ".txt"sv}, // for tester
		{"application/x-www-form-urlencoded"sv, ""sv},
		{"multipart/form-data"sv, ""sv},
		{"application/octet-stream"sv, ""sv},
	};

	inline const std::unordered_map<std::string_view, std::string_view> extension_to_mime_map =
	{
		{".html"sv, "text/html"sv},
		{".htm"sv, "text/htm"sv},
		{".png"sv, "image/png"sv},
		{".jpg"sv, "image/jpeg"sv},
		{".jpeg"sv, "image/jpeg"sv},
		{".ico"sv, "image/vnd.microsoft.icon"sv},
		{".pdf"sv, "application/pdf"sv},
		{".txt"sv, "text/plain"sv},
	};

	// clang-format on

	inline std::string generateIMFFixdate()
	{
		std::time_t time = std::time(nullptr);
		std::string time_string = "Www, Dd Mmm Yyyy Hh:Mm:Ss GMT";
		std::strftime(time_string.data(), time_string.size(), "%a, %d %b %Y %H:%M:%S GMT", std::gmtime(&time));
		return time_string;
	}

	inline std::string_view findHeaderValue(std::string_view field_lines, std::string_view field_name)
	{
		std::size_t idx = 0;
		while (idx < field_lines.length())
		{
			std::size_t colon_pos = field_lines.find(':', idx);
			if (colon_pos == std::string_view::npos) break;

			std::string_view name = field_lines.substr(idx, colon_pos - idx);
			if (ft::ciEqual(name, field_name))
			{
				std::size_t value_start = colon_pos + 1;
				if (value_start < field_lines.length()
					&& (field_lines[value_start] == ' ' || field_lines[value_start] == '\t'))
					value_start += 1;

				std::size_t crlf_pos = field_lines.find("\r\n", value_start);
				std::size_t value_end = (crlf_pos == std::string_view::npos) ? field_lines.length() : crlf_pos;
				if (value_end > value_start
					&& (field_lines[value_end - 1] == ' ' || field_lines[value_end - 1] == '\t'))
					value_start += 1;

				return field_lines.substr(value_start, value_end - value_start);
			}

			std::size_t crlf_pos = field_lines.find("\r\n", colon_pos);
			if (crlf_pos == std::string_view::npos) break;

			idx = crlf_pos + 2;
		}

		return {};
	}

	/**
	 * Return the decoded string
	 */
	inline std::string chunkedDecoder(std::string_view chunked) noexcept
	{
		std::string decoded;
		std::size_t idx = 0;

		while (idx < chunked.size())
		{
			std::size_t chunk_size_start = idx;
			while (HTTPRules::isHEXDIG(static_cast<unsigned char>(chunked[idx])))
			{
				idx += 1;
			}
			std::size_t chunk_size_len = idx - chunk_size_start;
			std::string_view chunk_size_sv = chunked.substr(chunk_size_start, chunk_size_len);
			std::size_t chunk_size;
			std::from_chars(chunk_size_sv.data(), chunk_size_sv.data() + chunk_size_sv.size(), chunk_size, 16);
			if (chunk_size == 0) break;
			std::size_t crlf_pos = chunked.find("\r\n", idx);
			std::size_t chunk_data_start = crlf_pos + HTTPRules::CRLF_LEN;
			std::size_t chunk_data_len = chunk_size;
			decoded.append(chunked.substr(chunk_data_start, chunk_data_len));
			idx = chunk_data_start + chunk_data_len + HTTPRules::CRLF_LEN;
		}
		return decoded;
	}
} // namespace http

#endif /* HTTP_UTILS_HPP */