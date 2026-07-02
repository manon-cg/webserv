#ifndef HTTPResponse_HPP
#define HTTPResponse_HPP

#include "LocationConfig.hpp"
#include "enum_utils.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <filesystem>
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

		void executeRequest(std::string active_directory, EMethod e_method, Client& activeClient);
		void buildResponse(Client& activeClient);

		/* getters */
		std::string getResponse() const;
		std::string getContentType() const;
		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;
		EHTTPStatusCode getStatusCode() const;
		std::string getRequestTarget() const;
		std::string getCgiResponse() const;
		std::string getCreatedPost() const;

		/* constructors */
		HTTPResponse(HTTPParser parser, std::string clientAddress);
		HTTPResponse();

	private:
		static constexpr int READSIZE{100};

		// for cgi
		std::vector<std::string> envp_vec_;
		std::vector<char*> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_{http::meta_variable_names.begin()};
		std::string cgi_path_;           // stored at a later point if it is CGI
		char* cgi_commands_[3]{nullptr}; // for freeing
		std::string cgi_output_;         // what we get back from the cgi script

		// to grab from parser
		bool valid_location_;
		LocationConfig request_location_;
		std::string client_address_;
		int server_idx_; // for grabbing proper server from Config
		EMethod request_method_;
		std::string request_body_;
		std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash,
						   ft::CaseInsensitiveEqual>
			request_field_line_map_;
		std::string_view request_field_line_;
		std::string request_target_;
		std::size_t request_content_length_;
		std::string query_string_;
		EHTTPStatusCode e_status_code_{EHTTPStatusCode::OK};
		std::string http_version_{"HTTP/1.1"};
		std::string body_;

		// created by response itself
		std::string created_post_;  // is stored when running a successful handlePOST, used in response 201
		std::string response_body_; // if execute() generates a body to be used in response
		std::string response_;
		std::string content_type_;
		bool was_cgi_{false};
		std::string error_page_file_path_; // stores the filepath if a pre-defined error page is grabbed
		std::filesystem::path target_path_;
		std::string path_info_;
		std::string extra_body_content_;

		/* store info from request */
		void storeQueryString(std::string_view total_target);
		void storeTargetPathAndInfo();

		/* execute */
		void handlePOST(std::string active_directory, Client& activeClient) noexcept;
		void handleGET(std::string active_directory, Client& activeClient);
		void handleDELETE(std::string active_directory) noexcept;
		std::string handleRedirect();
		void handlePostCgi(std::string active_directory, Client& activeClient);
		void handleGetCgi(std::string active_directory, Client& activeClient);
		EHandleDirReturn handleDirectory(std::string active_directory);

		/* envp */
		void generateEnv() noexcept;
		std::vector<std::string> getEnvpVec() const;
		std::vector<char*> getEnvp() const;
		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
		std::string generateEnvConfig(std::string_view meta_variable) noexcept;
		std::string generateEnvNetwork(std::string_view meta_variable) noexcept;
		void generateEnvRemaining() noexcept;

		/* building responses */
		void buildResponseBody();
		bool grabConfigDefinedPage();
		int buildCgiResponse(Client& activeClient);
		void generateAutoIndex(std::string folder_name);

		/* other */
		bool checkIfMethodAllowed(EMethod e_method);
		void updateRequestTarget(std::string locationName);
		std::string_view getExtensionFromType(std::string_view content_type) const;
};

#endif /* HTTPResponse_HPP */