#include "HTTPRequest.hpp"

int main(int argc, const char *argv[])
{
	std::string request_str = "GET /index.html HTTP/1.1\r\name: value1\r\nnAemE: value2, value3\r\nNAME: value5\r\nnamE: \"value6, value7\"\r\n\r\n";
	HTTPRequest http_request(request_str);
	http_request.parseHTTPRequest();
	// std::cout << http_request.getRequestLine() << "\n"
	// 		<< static_cast<int>(http_request.getMethod()) << "\n"
	// 		<< http_request.getRequestTarget() << "\n"
	// 		<< http_request.getHTTPVersion() << "\n";
	(void)argc;
	(void)argv;
	return 0;
}
