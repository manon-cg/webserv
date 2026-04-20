#include "HTTPResponse.hpp"

/** Construct a HTTPResponse object out of a HTTPRequest object. */
HTTPResponse::HTTPResponse(HTTPRequest request) : e_method_(request.getMethod())
{
	// when there's a getter for field_line_map, copy that as well
	std::cout << "Response constructor.\n";
}

/** Create a response_ string from the other variables stored in the object. */
int	HTTPResponse::buildResponse()
{
	// set length properly
	contentLength_ = body_.length();

	// compose the message
	response_ = "HTTP/1.1 " + std::to_string(code_) + codeMessage_ + "\r\n";
	response_ += "Content-Length: " + std::to_string(body_.length()) + "\n";
	/** add each existing header, some kind of check to see which exist or just 
	add all of them and some are empty strings? */
	response_ += "And now the other headers, etc, etc.\r\n";

	/** body to be grabbed from the proper url */
	response_ += "\r\n" + body_ + "\r\n";
	return 0;
}

/* Getters */
std::string HTTPResponse::getResponse() const
{
	return response_;
}
