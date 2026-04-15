#ifndef HTTPResponse_HPP
# define HTTPResponse_HPP

#include <string>

/** TODO: Eventually base this around HTTP request class. */
class HTTPResponse
{
	private:
		std::string response_ {"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\nThis is a response!\n"};
};

#endif /* HTTPResponse_HPP */