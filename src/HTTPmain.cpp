/** Temporary main to integrate into the server loop later */

#include "HTTPRequest.hpp"

int main(void)
{
	// a string that would be send by the client
	std::string requestStr = "GET /users HTTP/1.1r\r\nHost: fakehost.com\r\n\r\nBody content here\r\n";

	// create a request object from the input string
	HTTPRequest request(requestStr);

	// parse request, storing info from string in variables
	request.parseHTTPRequest();

	// print request for testing

	// option 1: request.executeRequest() or something along those lines, updating the obj
	// option 2: inside generateHTTPResponse we have an execution

	HTTPResponse response = request.generateHTTPResponse();

	response.printResponse();

	// add a string containing the actual response to the response object
	response.buildResponse();

	// print the response string we just built for testing
	std::cout << "\nPrinting the actual response line for return now:\n" << response.getResponse();

	return 0;
}