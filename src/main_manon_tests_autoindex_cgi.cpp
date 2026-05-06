#include "colors.hpp"
#include "HTTPParser.hpp"

#include <string.h> // for cgi test
#include <unistd.h> // for cgi test
#include <wait.h> // for cgi test

#include "utils_manon.hpp" // for autoindex tester

// int oldmain(int argc, char *argv[], char *envp[])
// {
// 	/** autoindex tester */
// 	// generateAutoIndex("src");
// 	/** autoindex tester done */


// 	// a string that would be send by the client

// 		// compulsory fields, make sure these are in the request
// 		// "Host"sv,
// 		// "Content-Type"sv,
// 		// "User-Agent"sv,

// 	// std::string requestStr = "POST /users HTTP/1.1r\r\nHost: fakehost.com\r\n\r\nBody content here\r\n";
// 	// std::string requestStr = "OPTION /indexhtml HTTP/1.2\r\nHost: fakehost.com\r\nContent-type: html/text\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 10\r\n\r\ndfdaaaaaaaaaab";
// 	// std::string requestStr = "GET /users HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: 49\r\nUser-Agent: 1, Mozilla/5.0 (<system-information>) <platform> (<platform-details>) <extensions>, 2\r\n\r\nname=FirstName+LastName&email=bsmth%40example.com";
// 	// std::string requestStr = "GET file.txt HTTP/1.1\r\nHost: fakehost.com\r\nContent-type: html/text\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 10\r\n\r\ndfdaaaaaaaaaab";
// 	// std::string requestStr = "GET eend.jpg HTTP/1.1\r\nHost: fakehost.com\r\nContent-type: html/text\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 10\r\n\r\ndfdaaaaaaaaaab";
// 	std::string requestStr = "POST /goodbye.py HTTP/1.1\r\nHost: fakehost.com\r\nContent-type: text/html\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 13\r\n\r\nmessage body!";
// 	// std::string requestStr = "GET /hello.py HTTP/1.1\r\nHost: fakehost.com\r\nContent-type: html/text\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 10\r\n\r\ndfdaaaaaaaaaab";

// 	// create a request object from the input string
// 	HTTPParser request(requestStr);
// 	// for testing cgi
// 	(void)argc;
// 	(void)argv;

// 	// for (int i = 0; envp[i]; i++)
// 	// 	std::cout << i << " = " << envp[i] << "\n";
// 	// envp[17] = PATH

// 	request.env_ = envp;

// 	// std::cout << "now going to parse.\n";
// 	// request.parse();

// 	// parse request, storing info from string in variables
// 	do
// 	{
// 		auto ret = request.parse(ERequestStatus::TIMEOUT);
// 		if (!ret.has_value())
// 		{
// 			std::cout << "Error\n";
// 			request.setStatusCode(ret.error());
// 			break;
// 		}
// 		else if (ret.value() == false)
// 		{
// 			std::cout << "Incomplete\n";
// 			request.setStatusCode(EHTTPStatusCode::BAD_REQUEST);
// 			break;
// 		}
// 		else if (ret.value() == true)
// 		{
// 			std::cout << "Success\n";
// 			request.executeRequest("www");
// 			break;
// 		}
// 	} while (true);

// 	// print request for testing
// 	std::cout << "now going to print.\n";
// 	request.print();

// 	std::cout << "now going to execute.\n";
// 	request.executeRequest();

// 	std::cout << "now going to generate response.\n";
// 	HTTPResponse response = request.generateHTTPResponse();

// 	std::cout << "now going to print resopnse.\n";
// 	response.printResponse();

// 	// add a string containing the actual response to the response object
// 	std::cout << "now going to build rrsponse.\n";
// 	response.buildResponse();

// 	// print the response string we just built for testing
// 	std::cout << "\n" << BRIGHT_CYAN << "Printing the actual response line for return now:\n" RESET
// 	          << response.getResponse();

// 	return 0;
// }
