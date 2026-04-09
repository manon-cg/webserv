#include "HTTPParser.hpp"

int main(int argc, const char *argv[])
{
	std::string request_str = "GET /api/users?1234 HTTP/1.1\r\nHost: localhost:2020\r\nUser-Agent: curl/7.81.0\r\nAccept: */*\r\n\r\nblah";
	HTTPParser http_request(request_str);
	http_request.parseRequestLine();
	// http_request.parseHeaders();
	std::cout << http_request.getRequestLine() << "\n"
			<< static_cast<int>(http_request.getMethod()) << "\n"
			<< http_request.getRequestTarget() << "\n"
			<< http_request.getHTTPVersion() << "\n";
	(void)argc;
	(void)argv;
	return 0;
}
