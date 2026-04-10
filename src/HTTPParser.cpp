#include "HTTPParser.hpp"
#include <array>
#include "ft.hpp"

HTTPParser::HTTPParser(std::string_view request) : request_(request)
{

}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseRequestLine()
{
	std::size_t request_line_end = request_.find("\r\n");
	if (request_line_end == std::string_view::npos) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	request_line_ = std::string_view(request_.data(), request_line_end);
	if (isRequestLine(request_line_) == false) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	auto request_result = extractRequestMethod();
	if (request_result.has_value() == false)
	{
		return std::unexpected(request_result.error());
	}
	extractRequestTarget();
	request_result = extractHTTPVersion();
	if (request_result.has_value() == false)
	{
		return std::unexpected(request_result.error());
	}
	std::cout << std::boolalpha << isLastChunk("0000 ; name = \"value\\\"with\\\"quotes\" ; name1 ; name2 ; name3 = a; name4 = a\r\n") << std::noboolalpha << "\n";
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::extractRequestMethod()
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
		return true;
	}
	else
	{
		return std::unexpected(EHTTPStatusCode::METHOD_NOT_ALLOWED);
	}
}

/**
 * Always returns true since I don't know how I should check for the target.
 * Probably should be handled by the execution.
 */
std::expected<bool, EHTTPStatusCode> HTTPParser::extractRequestTarget()
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::extractHTTPVersion()
{
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	if (http_version_ != "HTTP/1.1")
	{
		return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);
	}
	return true;
}

void HTTPParser::parseHeaders()
{
	std::size_t request_line_end = request_.find("\r\n");
	std::size_t header_line_end = request_.find("\r\n\r\n");
	if (header_line_end == std::string_view::npos)
	{
		std::cerr << "header_line_end Missing CRLF\n";
		return;
		// TODO: Error handling
	}
	const std::size_t header_line_start = request_line_end + CRLF_LEN;
	const std::size_t header_line_len = header_line_end - header_line_start;
	request_headers_ = std::string_view(request_.data() + header_line_start, header_line_len);
}

void HTTPParser::parseBody()
{
	// const std::size_t body_line_start = header_line_end + HEADER_BODY_SEP_LEN;
	// const std::size_t body_line_len = request_.size() - body_line_start;
	// request_body_ = std::string_view(request_.data() + body_line_start, body_line_len);
}

std::string_view HTTPParser::getResponse() const
{
	return response_;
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
