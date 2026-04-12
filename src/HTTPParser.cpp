#include "HTTPParser.hpp"
#include <array>
#include "ft.hpp"

HTTPParser::HTTPParser(std::string_view request) : request_(request)
{

}

std::expected<void, EHTTPStatusCode> HTTPParser::parseHTTPRequest() noexcept
{
	if (!isHTTPMessage(request_)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	auto request_line_ret = parseRequestLine();
	if (!request_line_ret.has_value())
	{
		std::unexpected(request_line_ret.error());
	}

	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::parseRequestLine() noexcept
{
	std::size_t request_line_len = request_.find("\r\n");
	request_line_ = std::string_view(request_.data(), request_line_len);

	auto request_result = extractMethod();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	request_result = extractRequestTarget();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	request_result = extractHTTPVersion();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::extractMethod() noexcept
{
	static const std::unordered_map<std::string_view, EMethod> method_map =
	{
		{"GET", EMethod::GET},
		{"HEAD", EMethod::HEAD},
		{"POST", EMethod::POST},
		{"DELETE", EMethod::DELETE},
	};
	const std::size_t space_pos = request_line_.find(' ');
	const std::string_view method_str = request_line_.substr(0, space_pos);
	auto method_map_it = method_map.find(method_str);
	if (method_map_it != method_map.end())
	{
		e_method_ = method_map_it->second;
	}
	else
	{
		return std::unexpected(EHTTPStatusCode::METHOD_NOT_ALLOWED);
	}

	return {};
}

/**
 * Currently never returns a status code since I don't know how I should check for the target.
 * Probably should be handled by the execution.
 */
std::expected<void, EHTTPStatusCode> HTTPParser::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);
	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::extractHTTPVersion() noexcept
{
	constexpr std::size_t HTTP_VERSION_SUPPORT_COUNT = 1;
	const std::array<std::string_view, HTTP_VERSION_SUPPORT_COUNT> http_versions =
	{
		{"HTTP/1.1"},
	};
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	for (std::string_view http_version : http_versions)
	{
		if (http_version == http_version_)
		{
			return {};
		}
	}

	return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);;
}

std::string_view HTTPParser::getRequestLine() const
{
	return request_line_;
}

EMethod HTTPParser::getMethod() const
{
	return e_method_;
}

std::string_view HTTPParser::getRequestTarget() const
{
	return request_target_;
}

std::string_view HTTPParser::getHTTPVersion() const
{
	return http_version_;
}
