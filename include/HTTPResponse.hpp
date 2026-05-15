#ifndef HTTPResponse_HPP
# define HTTPResponse_HPP

#include "enum_utils.hpp"
#include <string>
#include <filesystem>
// #include "HTTPParser.hpp"
#include <vector>

class HTTPParser;
class HTTPExecute;

/** TODO: Eventually base this around HTTP request class.
 * My suggestion would be:
 * 1. using the http request obj, store method & body properly in the response object + relevant headers
 * 2. make a response_ string, always starting with HTTP/1.1
 * 3. return this response_ string
 */
class HTTPResponse
{
	public:
		HTTPResponse();
		HTTPResponse(HTTPExecute execute); // constructor input: should be HTTP request object
		int	buildResponse(); // return an error code or something just in case?

		std::string	buildGenericErrorPage();

		/* getters */
		std::string getResponse() const;
		std::string getContentType() const;

		/* setters */
		void		setContentType(std::string type);

		/* debugging */
		void printResponse();

	private:
		//the current directory that the client is looking through
		std::string	filepath_{"/"};

		// std::string response_ {"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\nThis is a response!\n"};
		std::string response_ {""};

		/** Information from the request used to execute & find out what response should say */
		EMethod e_method_;
		// TODO: add variable for all the headers once that getter is set up
		// std::string request_target_;
		std::string http_version_ {"HTTP/1.1"};
		std::string field_line_;
		std::vector<std::string> allowed_methods_;

		/** Items that will actually end up in the response itself */
		EHTTPStatusCode code_ {EHTTPStatusCode::OK};
		std::string contentType_ {"image/vnd.microsoft.icon"}; // normal default should probably text/html
		int			contentLength_ {0};
		std::string body_ {"This is a default response!\n"};
		std::string cgi_response_ {}; // can contain headers & body, provided if request was CGI
};

#endif /* HTTPResponse_HPP */