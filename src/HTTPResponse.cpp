#include "HTTPResponse.hpp"

/** Construct a HTTPResponse object out of a HTTPRequest object. */
HTTPResponse::HTTPResponse()
{
	// make sure HTTPRequest is listed as a param and take most variables from there

	// set length properly
	contentLength_ = body_.length();
}

/** Create a response_ string from the other variables stored in the object. */
int	HTTPResponse::buildResponse()
{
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
