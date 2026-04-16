#ifndef HTTPResponse_HPP
# define HTTPResponse_HPP

#include <string>

/** TODO: Eventually base this around HTTP request class.
 * My suggestion would be:
 * 1. using the http request obj, store method & body properly in the response object + relevant headers
 * 2. make a response_ string, always starting with HTTP/1.1
 * 3. return this response_ string
 */
class HTTPResponse
{
	private:
		std::string response_ {"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\nThis is a response!\n"};

		// method variable (enum ?)
		// body variable (string)
		// return code
		// variables for whichever headers we think will be in our responses

		/** TODO: these should align with what we do in request, so some strings might need to be enums etc etc */
		std::string version_ {"HTTP/1.1"};
		int code_ {200};
		std::string codeMessage_ {"OK"};
		std::string contentType_ {"text/html"};
		std::string body_ {"This is a response!\n"};
};

#endif /* HTTPResponse_HPP */