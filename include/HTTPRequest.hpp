#ifndef HTTPRequest_HPP
# define HTTPRequest_HPP

# include "HTTPRules.hpp"
# include <expected>
# include <iostream>
# include <vector>
# include <unordered_map>

/**
 * TODO:
 * - Change parseHTTPRequest return to expected bool instead of void.
 * - Reason: Mentioned in the HTTPRules header file.
 */
class HTTPRequest : public HTTPRules
{
	private:
		enum class EMessageBody;

	public:
		HTTPRequest();
		HTTPRequest(std::string_view request);

		std::expected<void, EHTTPStatusCode> parseHTTPRequest() noexcept;

		std::string_view getRequestLine() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;
		std::string_view getFieldLine() const;
		std::string_view getMessageBody() const;
		EMessageBody getMessageBodyType() const;

	private:
		struct CaseInsensitiveHash
		{
			std::size_t operator()(std::string_view str) const;
		};

		struct CaseInsensitiveEqual
		{
			bool operator()(std::string_view lhs, std::string_view rhs) const;
		};

		enum class EMessageBody
		{
			NONE,
			CONTENT_LENGTH,
			CHUNKED,
		};

		static constexpr std::size_t GOLDEN_RATIO = 0x9e3779b1;

		std::string request_;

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
							HTTPRequest::CaseInsensitiveHash,
							HTTPRequest::CaseInsensitiveEqual> field_line_map_;
		std::size_t content_length_ {0};
		EMessageBody e_message_body_type_;
		std::expected<void, EHTTPStatusCode> parseFieldLine() noexcept;
		std::expected<void, EHTTPStatusCode> hasRequiredFieldNames() noexcept;
		void extractContentLength() noexcept;

		void extractFieldValueElements(std::string_view field_name, std::string_view field_value) noexcept;
		std::string_view stripDoubleQuotes(std::string_view quoted_string) noexcept;

		std::string_view message_body_;
		std::expected<void, EHTTPStatusCode> parseMessageBody() noexcept;
		std::expected<void, EHTTPStatusCode> parseEmptyBody() noexcept;
		std::expected<void, EHTTPStatusCode> parseContentLengthBody() noexcept;
		std::expected<void, EHTTPStatusCode> parseChunkedBody() noexcept;
};

#endif /* HTTPRequest_HPP */
