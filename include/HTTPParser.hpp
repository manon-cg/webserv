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
		struct CaseInsensitiveHash
		{
			std::size_t operator()(std::string_view str) const;
		};

		struct CaseInsensitiveEqual
		{
			bool operator()(std::string_view lhs, std::string_view rhs) const;
		};

		static constexpr std::size_t GOLDEN_RATIO = 0x9e3779b1;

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

		std::string_view field_line_;
		std::unordered_map<std::string_view,
							std::vector<std::string_view>,
							HTTPParser::CaseInsensitiveHash,
							HTTPParser::CaseInsensitiveEqual> field_line_map_;
		std::expected<void, EHTTPStatusCode> parseFieldLine() noexcept;

		std::string_view request_body_;

};

#endif /* HTTPParser_HPP */
