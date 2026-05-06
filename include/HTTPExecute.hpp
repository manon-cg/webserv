#ifndef HTTPEXECUTE_HPP
# define HTTPEXECUTE_HPP

#include "enum_utils.hpp"
#include <string>
#include <filesystem>

class HTTPParser;
class HTTPResponse;

class HTTPExecute
{
	public:
		HTTPExecute(const HTTPParser& parser);
		HTTPResponse generateHTTPResponse();
		void executeRequest(std::string activeDirectory, EMethod e_method);

		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;
		void handleDirectory(std::string activeDirectory);

	private:
		std::string response_body_; // if execute() generates a body to be used in response
		std::filesystem::path target_path_;

		HTTPParser parser_;
		EHTTPStatusCode e_status_code_;
		void handlePOST() noexcept;
		void handleGET(std::string activeDirectory);

};

#endif /* HTTPEXECUTE_HPP */
