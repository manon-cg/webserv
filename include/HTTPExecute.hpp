#ifndef HTTPEXECUTE_HPP
# define HTTPEXECUTE_HPP

#include "enum_utils.hpp"
#include "ft.hpp"
#include "LocationConfig.hpp"
#include <chrono>
#include <string>
#include <filesystem>
#include <unordered_map>
#include <vector>

class HTTPParser;
class HTTPResponse;
class Client;

class HTTPExecute
{
	public:
		enum class EHandleDirReturn {
		STORED_FILE,
		STORED_AUTOINDEX,
		NONE_AVAILABLE
		};	
	
		HTTPExecute();
		HTTPExecute(const HTTPParser& parser);
		HTTPResponse generateHTTPResponse();
		void executeRequest(std::string activeDirectory, EMethod e_method, Client& activeClient);
		bool checkIfMethodAllowed(EMethod e_method);

		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;
		EHandleDirReturn	handleDirectory(std::string activeDirectory);
		void updateRequestTarget(std::string locationName);

		EHTTPStatusCode getStatusCode() const;
		EMethod getMethod() const;
		std::string getFieldLine() const;
		std::string getRequestTarget() const;
		std::string getMessageBody() const;
		std::vector<std::string> getAllowedMethods() const;
		std::size_t getContentLength() const;
		std::unordered_map<std::string_view,
					std::vector<std::string_view>,
					ft::CaseInsensitiveHash,
					ft::CaseInsensitiveEqual> getFieldLineMap() const;
		std::string	getCgiResponse() const;

		void		generateAutoIndex(std::string folderName);
		std::string getExtensionFromType(std::string_view content_type) const;
		void		setCGIStartTime();
		void		setCGIFD(int fd);
		void		setCGIPid(pid_t pid);
		std::chrono::steady_clock::time_point	getCGIStartTime(void) const;

	private:
		std::string response_body_; // if execute() generates a body to be used in response
		std::filesystem::path target_path_;

		EMethod e_method_;
		std::string field_line_;
		std::string request_target_;
		std::string message_body_;
		EHTTPStatusCode e_status_code_;
		std::unordered_map<std::string_view,
							std::vector<std::string_view>,
							ft::CaseInsensitiveHash,
							ft::CaseInsensitiveEqual> field_line_map_;
		std::size_t content_length_ {0};
		bool valid_location_;
		LocationConfig request_location_;
		std::vector<std::string> allowed_methods_;
		std::string	cgi_path_; // stored at a later point if it is CGI
		std::string cgi_response_ {}; // string read from CGI
		std::string index_ {}; // from config file
		std::string upload_path_; // from config file
		bool		auto_index_; // from config file
		int			cgi_fd_ {-1};
		pid_t		cgi_pid_;
		std::chrono::steady_clock::time_point		cgiStartTime_; /*CGI start time*/

		void	handlePOST(std::string activeDirectory, Client& activeClient) noexcept;
		void	handleGET(std::string activeDirectory, Client& activeClient);
		void	handlePostCgi(std::string activeDirectory, Client& activeClient);
		void 	handleGetCgi(std::string activeDirectory, Client& activeClient);

};

#endif /* HTTPEXECUTE_HPP */
