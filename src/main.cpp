#include "HTTPParser.hpp"

int main(int argc, const char *argv[])
{
	std::string request_str = "GET /index.html HTTP/1.1\r\nContent-Length: 42\r\nX-Custom-Header: value1, value2, value3\r\nCookie: session=abc123; theme=dark\r\nX-Quoted-Header: \"hello, world\", \"foo\"bar\", normal-token\r\nX-Mixed-Case: value1, VALUE2, Value3\r\nX-Obs-Text: café\r\nX-Whitespace:    lots   ,   of   ,   spaces   \r\n\r\n";
	HTTPParser http_request(request_str);
	http_request.parseHTTPRequest();
	// std::cout << http_request.getRequestLine() << "\n"
	// 		<< static_cast<int>(http_request.getMethod()) << "\n"
	// 		<< http_request.getRequestTarget() << "\n"
	// 		<< http_request.getHTTPVersion() << "\n";
	(void)argc;
	(void)argv;
	return 0;
}
