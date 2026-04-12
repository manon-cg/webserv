#ifndef HTTPParser_HPP
# define HTTPParser_HPP

# include "HTTPRules.hpp"
# include <expected>
# include <iostream>
# include <vector>
# include <unordered_map>

class HTTPParser : public HTTPRules
{
	public:
		HTTPParser(std::string_view request);

		std::expected<void, EHTTPStatusCode> parseHTTPRequest() noexcept;

		std::string_view getRequestLine() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;

	private:
		std::string request_;
		std::string response_;

		std::string_view request_line_;
		EMethod e_method_;
		std::string_view request_target_;
		std::string_view http_version_;
		std::expected<void, EHTTPStatusCode> parseRequestLine() noexcept;
		std::expected<void, EHTTPStatusCode> extractMethod() noexcept;
		std::expected<void, EHTTPStatusCode> extractRequestTarget() noexcept;
		std::expected<void, EHTTPStatusCode> extractHTTPVersion() noexcept;

		std::string_view request_headers_;
		std::unordered_map<std::string_view, std::string_view> field_lines;

		std::string_view request_body_;
};

#endif /* HTTPParser_HPP */
