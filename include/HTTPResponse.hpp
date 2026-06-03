#ifndef HTTPResponse_HPP
#define HTTPResponse_HPP

#include "LocationConfig.hpp"
#include "enum_utils.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <filesystem>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class HTTPParser;
class HTTPExecute;
class Client;

class HTTPResponse
{
	public:
		enum class EHandleDirReturn
		{
			STORED_FILE,
			STORED_AUTOINDEX,
			NONE_AVAILABLE
		};

		HTTPResponse(HTTPParser& parser, Client& client);

		void executeRequest(std::string activeDirectory, EMethod e_method);
		bool checkIfMethodAllowed(EMethod e_method);

		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;
		EHandleDirReturn handleDirectory(std::string activeDirectory);
		void updateRequestTarget(std::string locationName);

		EHTTPStatusCode getStatusCode() const;
		EMethod getMethod() const;
		std::string getFieldLine() const;
		std::string getRequestTarget() const;
		std::string getMessageBody() const;
		// std::vector<std::string> getAllowedMethods() const;
		std::size_t getContentLength() const;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
						   ft::CaseInsensitiveEqual>
			getFieldLineMap() const;
		std::string getCgiResponse() const;
		std::string getCreatedPost() const;

		void generateAutoIndex(std::string folderName);
		std::string_view	getExtensionFromType(std::string_view content_type) const;
		std::string			getContentTypeFromExtension(std::string_view  extension) const;

		static int readFromPipe(int fd, std::string& content); // TODO: make nonstatic??
		void generateEnv() noexcept;

		std::vector<std::string> getEnvpVec() const;
		std::vector<char*> getEnvp() const;

		int buildResponse();
		std::string buildGenericErrorPage(std::string extraBody);
		int buildResponseBody();
		bool grabConfigDefinedPage();
		int buildCgiResponse();

		/* getters */
		std::string getResponse() const;
		std::string getContentType() const;

		/* debugging */
		void printResponse();

	private:
		static constexpr int READSIZE{100};

		std::vector<std::string> envp_vec_;
		std::vector<char*> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_{http::meta_variable_names.begin()};

		std::string response_body_; // if execute() generates a body to be used in response
		std::filesystem::path target_path_;

		bool valid_location_;
		LocationConfig request_location_;
		// std::vector<std::string> allowed_methods_;
		std::string cgi_path_;     // stored at a later point if it is CGI
		std::string cgi_output_;
		// to differentiate from a FULL cgi response
		// std::string index_;       // from config file
		// std::string upload_path_; // from config file
		// bool auto_index_;         // from config file
		std::string client_address_;
		std::string created_post_; // is stored when running a successful handlePOST, used in response 201
		int server_idx_; // for grabbing proper server from Config
		EMethod		request_method_;
		std::string	request_body_;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
		   ft::CaseInsensitiveEqual>	request_field_line_map_;
		std::string_view	request_field_line_;

		std::string filepath_{"/"}; // request target
		std::string response_;
		EHTTPStatusCode e_status_code_{EHTTPStatusCode::OK};
		EHTTPStatusCode status_code_from_parser_;
		std::string http_version_{"HTTP/1.1"};
		std::string request_target_;
		std::string content_type_;
		std::string message_body_;
		std::size_t content_length_{0};
		std::string body_;
		bool was_cgi_{false};
		std::map<int, std::string> error_pages_;
		std::map<std::string, std::string> cgi_headers_;
		std::string cgi_body_;

		char* cgi_commands_[3]{nullptr}; // for freeing

		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
		std::string generateEnvConfig(std::string_view meta_variable) noexcept;
		std::string generateEnvNetwork(std::string_view meta_variable) noexcept;
		void generateEnvRemaining() noexcept;

		void handlePOST(std::string activeDirectory) noexcept;
		void handleGET(std::string activeDirectory);
		void handleDELETE(std::string activeDirectory) noexcept;
		void handlePostCgi(std::string activeDirectory);
		void handleGetCgi(std::string activeDirectory);
};

#endif /* HTTPResponse_HPP */