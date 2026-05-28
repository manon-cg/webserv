#ifndef HTTPParser_HPP
#define HTTPParser_HPP

#include "HTTPRules.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <array>
#include <expected>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class LocationConfig;
class HTTPResponse;
class Client;
class Server;

class HTTPParser : public HTTPRules
{
	public:
		HTTPParser(Client& client, Server& server);

		std::expected<bool, EHTTPStatusCode>
			parse(ERequestStatus e_request_status = ERequestStatus::INCOMPLETE) noexcept;
		void appendMessageBody(std::string_view append) noexcept;

		void print() const;

		void setClient(Client& client);
		void setServer(Server& server);
		void setLocationConfig(LocationConfig& location_config);
		void setRequest(std::string_view request);
		void setMessageBody(std::string_view message_body);
		void setStatusCode(EHTTPStatusCode e_status_code);
		void setRequestStatus(ERequestStatus e_request_status);
		void setLocation(std::vector<LocationConfig> locationVec_);

		EHTTPStatusCode getStatusCode() const;
		std::string_view getRequestLine() const;
		std::string_view getFieldLine() const;
		std::string getMessageBody() const;
		std::string getMessageError() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;
		std::size_t getContentLength() const;
		EMessageBody getMessageBodyType() const;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
						   ft::CaseInsensitiveEqual>
			getFieldLineMap() const;
		LocationConfig getLocation() const;
		bool getValidLocation() const;
		std::vector<std::string> getAllowedMethods() const;
		std::string getIndex() const;
		std::string getUploadPath() const;
		bool getAutoIndex() const;

	private:
		enum class ERequestState
		{
			START_LINE,
			FIELD_LINE,
			MESSAGE_BODY,
			END,
		};
		ERequestState e_request_state_{ERequestState::START_LINE};
		ERequestStatus e_request_status_{ERequestStatus::INCOMPLETE};
		EHTTPStatusCode e_status_code_{EHTTPStatusCode::OK};
		EMethod e_method_;
		EMessageBody e_message_body_type_;
		std::string request_; // Stores start_line and field_line except for message_body;
		std::string message_body_;
		std::string message_error_;
		std::string hostname_;
		std::string_view request_line_;
		std::string request_target_;
		std::string_view http_version_;
		std::string_view field_line_;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
						   ft::CaseInsensitiveEqual>
			field_line_map_;
		std::size_t content_length_{0};

		Client* client_{nullptr};
		Server* server_{nullptr};
		LocationConfig* request_location_{nullptr}; // TODO: default value for when there's no location?
		std::vector<std::string> allowed_methods_;
		std::string index_;
		bool valid_location_{false};
		std::string upload_path_;
		bool auto_index_;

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
		std::expected<bool, EHTTPStatusCode> checkResult(std::expected<bool, EHTTPStatusCode> result) noexcept;
		void extractFieldValueElements(std::string_view field_name, std::string_view field_value,
									   unsigned char delimiter = ',') noexcept;
		std::string_view stripDoubleQuotes(std::string_view quoted_string) noexcept;
};

#endif /* HTTPParser_HPP */
