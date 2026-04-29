#ifndef HTTPResponse_HPP
# define HTTPResponse_HPP

#include "enum_utils.hpp"
#include <string>
// #include "HTTPRequest.hpp"

class HTTPRequest;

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
		HTTPResponse(HTTPRequest request); // constructor input: should be HTTP request object
		int	buildResponse(); // return an error code or something just in case?

		/* getters */
		std::string getResponse() const;

		/* debugging */
		void printResponse();

	private:
		// std::string response_ {"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\nThis is a response!\n"};
		std::string response_ {""};

		/** Information from the request used to execute & find out what response should say */
		EMethod e_method_;
		// TODO: add variable for all the headers once that getter is set up
		std::string request_target_;
		std::string http_version_;
		std::string field_line_;

		/** Items that will actually end up in the response itself */
		// std::string version_ {"HTTP/1.1"};
		int			code_ {200};
		std::string codeMessage_ {"OK"};
		std::string contentType_ {"text/html"};
		int			contentLength_ {0};
		std::string body_ {"This is a response!\n"};
};

#endif /* HTTPResponse_HPP */