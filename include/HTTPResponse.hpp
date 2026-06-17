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

		HTTPResponse(HTTPParser* parser, std::string clientAddress);
		HTTPResponse();

		void executeRequest(std::string active_directory, EMethod e_method, Client& activeClient);
		bool checkIfMethodAllowed(EMethod e_method);

		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;
		EHandleDirReturn handleDirectory(std::string active_directory);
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

		int buildResponse(Client& activeClient);
		std::string buildGenericErrorPage(std::string extraBody);
		int buildResponseBody();
		bool grabConfigDefinedPage();
		int buildCgiResponse(Client& activeClient);

		/* getters */
		std::string getResponse() const;
		std::string getContentType() const;

		/* debugging */
		void printResponse();

	private:
		static constexpr int READSIZE{100};

		// for cgi
		std::vector<std::string> envp_vec_;
		std::vector<char*> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_{http::meta_variable_names.begin()};
		std::string cgi_path_;     // stored at a later point if it is CGI
		char* cgi_commands_[3]{nullptr}; // for freeing
		std::string cgi_output_;		// to differentiate from a FULL cgi response
		std::string cgi_body_;
		std::map<std::string, std::string> cgi_headers_;

		// to grab from parser
		bool valid_location_;
		LocationConfig request_location_;
		std::string client_address_;
		int server_idx_; // for grabbing proper server from Config
		EMethod		request_method_;
		std::string	request_body_;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
		   ft::CaseInsensitiveEqual>	request_field_line_map_;
		std::string_view	request_field_line_;
		EHTTPStatusCode status_code_from_parser_;
		std::string request_target_;
		std::size_t	request_content_length_;
		std::string	query_string_ {""};

		// TODO: these can probably be handled better
		EHTTPStatusCode e_status_code_{EHTTPStatusCode::OK};
		std::string http_version_{"HTTP/1.1"};
		std::string body_;

		// created by response itself
		std::string created_post_; // is stored when running a successful handlePOST, used in response 201
		std::string response_body_; // if execute() generates a body to be used in response
		std::string response_;
		std::string content_type_;
		bool was_cgi_{false};
		std::string	error_page_file_path_; // stores the filepath if a pre-defined error page is grabbed
		std::filesystem::path target_path_;
		std::string	path_info_ {""};
		std::string	extra_body_content_ {""}; // TODO: if we want this implemented for bad request we'll need it in parser

		// functions
		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
		std::string generateEnvConfig(std::string_view meta_variable) noexcept;
		std::string generateEnvNetwork(std::string_view meta_variable) noexcept;
		void generateEnvRemaining() noexcept;

		void	storeQueryString(std::string_view total_target);
		void	storeTargetPathAndInfo();

		void handlePOST(std::string active_directory, Client& activeClient) noexcept;
		void handleGET(std::string active_directory, Client& activeClient);
		void handleDELETE(std::string active_directory) noexcept;
		void handlePostCgi(std::string active_directory, Client& activeClient);
		void handleGetCgi(std::string active_directory, Client& activeClient);
};

#endif /* HTTPResponse_HPP */