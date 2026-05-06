/** Temporary main to integrate into the server loop later */

#include "colors.hpp"
#include "Client.hpp"
#include "Config.hpp"
#include "HTTPData.hpp"
#include "HTTPParser.hpp"
#include "HTTPResponse.hpp"

/**	Little to do list for myself
 *	-create class to bridge the gap and combine everything needed into one
 *	-catch response
 *	more to be added
*/

// int HTTPmain(Client clientData, std::vector<LocationConfig> locationVec_)
// {
// 	// a string that would be send by the client

// 		// compulsory fields, make sure these are in the request
// 		// "Host"sv,
// 		// "Content-Type"sv,
// 		// "User-Agent"sv,

// 	HTTPData	data(clientData, locationVec_);

// 	// std::string requestStr = "POST /users HTTP/1.1r\r\nHost: fakehost.com\r\n\r\nBody content here\r\n";
// 	std::string requestStr = "GET /indexhtml HTTP/1.1\r\nHost: fakehost.com\r\nContent-type: text/html\r\nUser-Agent: curl/8.6.0\r\nAccept-Language: en-us\r\ncontent-length: 10\r\n\r\ndfdaaaaaaaaaab";
// 	// std::string requestStr = "GET /users HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: 49\r\nUser-Agent: 1, Mozilla/5.0 (<system-information>) <platform> (<platform-details>) <extensions>, 2\r\n\r\nname=FirstName+LastName&email=bsmth%40example.com";

// 	// create a request object from the input string
// 	HTTPParser request(requestStr);

// 	// parse request, storing info from string in variables
// 	//request.parseHTTPParser(); temporarily removed because branch not updated

// 	// print request for testing
// 	//request.print();

// 	// option 1: request.executeRequest() or something along those lines, updating the obj
// 	// option 2: inside generateHTTPResponse we have an execution

// 	HTTPResponse response = request.generateHTTPResponse();

// 	response.printResponse();

// 	// add a string containing the actual response to the response object
// 	response.buildResponse();

// 	// print the response string we just built for testing
// 	std::cout << "\n" << BRIGHT_CYAN << "Printing the actual response line for return now:\n" RESET << response.getResponse();

// 	return 0;
// }
