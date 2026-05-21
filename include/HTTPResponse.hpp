#ifndef HTTPResponse_HPP
# define HTTPResponse_HPP

#include "enum_utils.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <map>

class HTTPParser;
class HTTPExecute;

class HTTPResponse
{
	public:
		HTTPResponse();
		HTTPResponse(HTTPExecute execute);

		int         buildResponse();
		std::string buildGenericErrorPage(std::string extraBody);
		int			buildResponseBody();
		bool		grabConfigDefinedPage();

		/* getters */
		std::string getResponse() const;
		std::string getContentType() const;

		/* debugging */
		void printResponse();

	private:
		std::string              filepath_{"/"}; // request target
		std::string              response_{""};
		EMethod                  e_method_;
		std::string              http_version_{"HTTP/1.1"};
		std::string              field_line_;
		std::vector<std::string> allowed_methods_;
		EHTTPStatusCode          code_{EHTTPStatusCode::OK};
		int						content_length_{0};
		std::string				content_type_{""};
		std::string              body_{""};
		bool                     was_cgi_{false};   // TODO: add to execute and set to true there if CGI
		std::string              cgi_response_{""}; // can contain headers & body, provided if request was CGI
		std::map<int, std::string>	error_pages_;
		std::string created_post_ {""}; // is stored when running a successful handlePOST, used in response 201
};

#endif /* HTTPResponse_HPP */