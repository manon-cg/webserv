#ifndef HTTPRequest_HPP
# define HTTPRequest_HPP

# include "HTTPRules.hpp"
# include "HTTPResponse.hpp"
# include "ft.hpp"
# include "http_utils.hpp"
# include <expected>
# include <iostream>
# include <vector>
# include <unordered_map>
# include <unordered_set>

class HTTPRequest : public HTTPRules
{
	private:
		enum class EMessageBody;

	public:
		char **env_; // for testing cgi

		HTTPRequest();
		HTTPRequest(std::string_view request);

		std::expected<bool, EHTTPStatusCode> parse(ERequestStatus e_request_status = ERequestStatus::INCOMPLETE) noexcept;
		void appendMessageBody(std::string_view append, ERequestStatus status = ERequestStatus::INCOMPLETE) noexcept;
		HTTPResponse generateHTTPResponse();
		void executeRequest();

		void print() const;

		void setRequest(std::string_view request);
		void setMessageBody(std::string_view message_body);
		void setStatusCode(EHTTPStatusCode status_code);
		EHTTPStatusCode getStatusCode() const;
		std::string_view getRequestLine() const;
		std::string_view getFieldLine() const;
		std::string_view getMessageBody() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;
		EMessageBody getMessageBodyType() const;
		std::string getResponseBody() const;
		std::unordered_map<std::string_view,
							std::vector<std::string_view>,
							ft::CaseInsensitiveHash,
							ft::CaseInsensitiveEqual> getFieldLineMap() const;
		std::vector<std::string> getEnvp() const;

		// can be privatised when we have an execute it's run within
		void handleGET();

	private:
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
							ft::CaseInsensitiveHash,
							ft::CaseInsensitiveEqual> field_line_map_;
		std::vector<std::string> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_ {http::meta_variable_names.begin()};
		std::size_t content_length_ {0};
		EMessageBody e_message_body_type_;

		// Data obtained from the message-body
		// It is stored seperately from request_ as it may need to be expanded.
		std::string message_body_;

		void handlePOST() noexcept;

		std::expected<bool, EHTTPStatusCode> parseRequestLine() noexcept;
		std::expected<bool, EHTTPStatusCode> parseFieldLine() noexcept;
		std::expected<bool, EHTTPStatusCode> parseMessageBody() noexcept;

		std::expected<bool, EHTTPStatusCode> extractMethod() noexcept;
		std::expected<bool, EHTTPStatusCode> extractRequestTarget() noexcept;
		std::expected<bool, EHTTPStatusCode> extractHTTPVersion() noexcept;
		std::expected<bool, EHTTPStatusCode> validateFieldLines() noexcept;
		void generateEnv() noexcept;
		std::optional<std::string> generateEnvOther() noexcept;
		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
		std::expected<bool, EHTTPStatusCode> parseEmptyBody() noexcept;
		std::expected<bool, EHTTPStatusCode> parseContentLengthBody() noexcept;
		std::expected<bool, EHTTPStatusCode> parseChunkedBody() noexcept;

		std::string response_body_; // if execute() generates a body to be used in response


		void extractContentLength() noexcept;
		void extractFieldValueElements(std::string_view field_name, std::string_view field_value, unsigned char delimiter = ',') noexcept;
		std::string_view stripDoubleQuotes(std::string_view quoted_string) noexcept;
};

#endif /* HTTPRequest_HPP */
