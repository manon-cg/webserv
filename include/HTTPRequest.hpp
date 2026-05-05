#ifndef HTTPRequest_HPP
# define HTTPRequest_HPP

# include "HTTPRules.hpp"
# include "HTTPResponse.hpp"
# include <expected>
# include <iostream>
# include <vector>
# include <unordered_map>
# include <filesystem>
# include <array>

class HTTPRequest : public HTTPRules
{
	private:
		enum class EMessageBody;
		struct CaseInsensitiveHash;
		struct CaseInsensitiveEqual;

	public:
		HTTPRequest();
		char **env_; // for testing cgi

		HTTPRequest(std::string_view request);

		std::expected<bool, EHTTPStatusCode> parse(ERequestStatus e_request_status = ERequestStatus::INCOMPLETE) noexcept;
		void appendMessageBody(std::string_view append, ERequestStatus status = ERequestStatus::INCOMPLETE) noexcept;
		HTTPResponse generateHTTPResponse();
		void executeRequest(std::string activeDirectory);

		void print() const;

		void setStatusCode(EHTTPStatusCode status_code);
		EHTTPStatusCode getStatusCode() const;
		std::string_view getRequestLine() const;
		std::string_view getFieldLine() const;
		std::string_view getMessageBody() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;
		EMessageBody getMessageBodyType() const;
		std::string		getResponseBody() const;
		std::filesystem::path		getTargetPath() const;
		std::unordered_map<std::string_view,
							std::vector<std::string_view>,
							HTTPRequest::CaseInsensitiveHash,
							HTTPRequest::CaseInsensitiveEqual> getFieldLineMap() const;

		// can be privatised when we have an execute it's run within
		void handleGET(std::string activeDirectory);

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

		enum class ERequestState
		{
			START_LINE,
			FIELD_LINE,
			MESSAGE_BODY,
			END,
		};

		static constexpr std::size_t GOLDEN_RATIO = 0x9e3779b1;
		ERequestStatus e_request_status_ {ERequestStatus::INCOMPLETE};
		ERequestState e_request_state_ {ERequestState::START_LINE};

		std::string request_; // Stores start_line and field_line except for message_body;
		EHTTPStatusCode e_status_code_ {EHTTPStatusCode::OK};

		// Data obtained from the start-line
		std::string_view request_line_;
		EMethod e_method_;
		std::string_view request_target_;
		std::string_view http_version_;

		// Data obtained from the field-line
		std::string_view field_line_;
		std::unordered_map<std::string_view,
							std::vector<std::string_view>,
							HTTPRequest::CaseInsensitiveHash,
							HTTPRequest::CaseInsensitiveEqual> field_line_map_;
		std::size_t content_length_ {0};
		EMessageBody e_message_body_type_;

		// Data obtained from the message-body
		// It is stored seperately from request_ as it may need to be expanded.
		std::string message_body_;
		std::filesystem::path target_path_;

		void handlePOST() noexcept;

		std::expected<bool, EHTTPStatusCode> parseRequestLine() noexcept;
		std::expected<bool, EHTTPStatusCode> parseFieldLine() noexcept;
		std::expected<bool, EHTTPStatusCode> parseMessageBody() noexcept;

		std::expected<bool, EHTTPStatusCode> extractMethod() noexcept;
		std::expected<bool, EHTTPStatusCode> extractRequestTarget() noexcept;
		std::expected<bool, EHTTPStatusCode> extractHTTPVersion() noexcept;
		std::expected<bool, EHTTPStatusCode> validateFieldLines() noexcept;
		std::expected<bool, EHTTPStatusCode> parseEmptyBody() noexcept;
		std::expected<bool, EHTTPStatusCode> parseContentLengthBody() noexcept;
		std::expected<bool, EHTTPStatusCode> parseChunkedBody() noexcept;

		std::string response_body_; // if execute() generates a body to be used in response


		void extractContentLength() noexcept;
		void extractFieldValueElements(std::string_view field_name, std::string_view field_value, unsigned char delimiter = ',') noexcept;
		std::string_view stripDoubleQuotes(std::string_view quoted_string) noexcept;
};

#endif /* HTTPRequest_HPP */
