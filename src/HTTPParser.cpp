#include "HTTPParser.hpp"
#include "ft.hpp"

HTTPParser::HTTPParser(std::string_view request) : request_(request)
{

}

EHTTPStatusCode HTTPParser::getStatusCode()
{
	static const std::unordered_map<EMethod, EHTTPStatusCode> status_codes =
	{
		{EMethod::GET, EHTTPStatusCode::OK},
		{EMethod::HEAD, EHTTPStatusCode::OK},
		{EMethod::POST, EHTTPStatusCode::OK},
		{EMethod::DELETE, EHTTPStatusCode::NO_CONTENT},
	};
	auto status_code_it = status_codes.find(e_method_);
	if (status_code_it != status_codes.end())
	{
		return (status_code_it->second);
	}
	else
	{
		return EHTTPStatusCode::BAD_REQUEST;
	}
}

EHTTPStatusCode HTTPParser::requestMethod()
{
	static const std::unordered_map<std::string_view, EMethod> method_map =
	{
		{"GET", EMethod::GET},
		{"HEAD", EMethod::HEAD},
		{"POST", EMethod::POST},
		{"DELETE", EMethod::DELETE},
	};
	std::size_t space_pos = request_line_.find(' ');
	if (space_pos == std::string_view::npos)
	{
		return EHTTPStatusCode::BAD_REQUEST;
	}
	std::string_view method_str = request_line_.substr(0, space_pos);
	auto method_map_it = method_map.find(method_str);
	if (method_map_it != method_map.end())
	{
		e_method_ = method_map_it->second;
	}
	return getStatusCode();
}

void HTTPParser::requestTarget()
{
	std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	if (second_space_pos == std::string_view::npos)
	{
		std::cerr << "request_line_ missing SP\n";
		return;
		// TODO: Error handling
	}
	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);
	// std::cout << isOriginForm(request_target_) ? "true" : "false" << "\n";
}

void HTTPParser::requestVersion()
{
	std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	if (second_space_pos == std::string_view::npos)
	{
		std::cerr << "request_line_ missing SP\n";
		return;
		// TODO: Error handling
	}
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
}

void HTTPParser::parseRequestLine()
{
	std::size_t request_line_end = request_.find("\r\n");
	if (request_line_end == std::string_view::npos)
	{
		std::cerr << "request_line_end Missing CRLF\n";
		return;
		// TODO: Error handling
	}
	request_line_ = std::string_view(request_.data(), request_line_end);
	requestMethod();
	requestTarget();
	requestVersion();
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
