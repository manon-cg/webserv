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

		std::expected<bool, EHTTPStatusCode> parseRequestLine();
		void parseHeaders();
		void parseBody();

		std::string_view getResponse() const;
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
		std::expected<bool, EHTTPStatusCode> extractRequestMethod();
		std::expected<bool, EHTTPStatusCode> extractRequestTarget();
		std::expected<bool, EHTTPStatusCode> extractHTTPVersion();

		std::string_view request_headers_;
		std::unordered_map<std::string_view, std::string_view> header_key_values_;

		std::string_view request_body_;


};

#endif /* HTTPParser_HPP */
