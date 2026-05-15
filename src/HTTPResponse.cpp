#include "HTTPResponse.hpp"
#include "HTTPParser.hpp"
#include "HTTPExecute.hpp"
#include <iostream>

#include "colors.hpp"

/** Default constructor */
HTTPResponse::HTTPResponse()
{

}

/** Construct a HTTPResponse object out of a HTTPParser object. */
HTTPResponse::HTTPResponse(HTTPExecute execute) : filepath_(execute.getTargetPath()),
												e_method_(execute.getMethod()),
												// request_target_(request.getRequestTarget()),
												// http_version_(request.getHTTPVersion()),
												field_line_(execute.getFieldLine()),
												allowed_methods_(execute.getAllowedMethods()),												
												code_(execute.getStatusCode()),
												body_(execute.getResponseBody()),
												cgi_response_(execute.getCgiResponse())
												
{
	// when there's a getter for field_line_map, copy that as well
	std::cout << "Response constructor.\n";
}

/** Creates a HTML page containing the status code and message, to be used 
 * as the body for a response. TODO: instead of return string, we could 
 * store the error pages as response_body_? 
 */
std::string	HTTPResponse::buildGenericErrorPage()
{
	std::string page_content = "<!DOCTYPE html>\n<html>\n<body>\n<h1>";
	page_content += toString(code_);
	page_content += "</h1>\n<p>This is where we would put a cat picture.</p>\n";
	page_content += "</body>\n</html>\n";

	std::cout << BRIGHT_YELLOW "ERROR PAGE GENERATED::\n" RESET;
	std::cout << page_content;
	std::cout << BRIGHT_YELLOW "---------\nEND PAGE:\n" RESET;

	return page_content;
}

/** Create a response_ string from the other variables stored in the object. */
int	HTTPResponse::buildResponse()
{
	if (cgi_response_.length() > 0)
	{
		response_ = http_version_ + " " + toString(code_) + "\r\n";
		response_ += cgi_response_;
		/** could possibly move this to a second function where the cgi_response_
		is properly parsed and we can add missing headers if needed ? */
	}
	else
	{
		// set length properly
		contentLength_ = body_.length();

		// compose the message
		// response_ = http_version_ + " " + std::to_string(code_) + " " + codeMessage_ + "\r\n";
		response_ = http_version_ + " " + toString(code_) + "\r\n";

		// check if each header exists and otherwise don't print it
		response_ += "Content-Type: " + getContentType() + "\r\n";
		response_ += "Content-Length: " + std::to_string(body_.length()) + "\r\n";
		if (code_ == EHTTPStatusCode::METHOD_NOT_ALLOWED)
		{
			response_ += "Allow: ";
			for (std::size_t idx = 0; idx < allowed_methods_.size(); idx += 1)
			{
				if (idx > 0)
					response_ += ", ";
				response_ += allowed_methods_[idx];
			}
			response_ += "\r\n";
		}

		/** add each existing header, some kind of check to see which exist or just
		add all of them and some are empty strings? */
		// response_ += "And now the other headers, etc, etc.\r\n";

		/** body grabbed from request */
		response_ += "\r\n" + body_ + "\r\n";
		//printResponse();
	}

	return 0;
}

/* Getters */
std::string HTTPResponse::getResponse() const
{
	return response_;
}

std::string HTTPResponse::getContentType() const
{
	//return contentType_;
	std::filesystem::path	p(filepath_);
	std::string				ext = p.extension().string();
	std::cout << "extension is " << ext << std::endl;
	if (ext == ".html")
		return "text/html";
	if (ext == ".htm")
		return "text/htm";
	if (ext == ".png")
		return "image/png";
	if (ext == ".jpeg" || ext == "jpg")
		return "image/jpeg";
	if (ext == ".ico")
		return "image/vnd.microsoft.icon";
	if (ext == ".pdf")
		return "application/pdf";
	if (ext == ".txt")
		return "text/plain";
	return ("text/html");
}

/* Setters */
void	HTTPResponse::setContentType(std::string type)
{
	contentType_ = type;
}

/* Debugging */
void HTTPResponse::printResponse()
{
	std::cout << BRIGHT_BLUE "Response object print:" << RESET << "\n";

	std::cout	<< "http_version_: " << http_version_ << "\n"
				<< "field_line_: " << field_line_ << "\n"
				<< "method: " << static_cast<int>(e_method_) << "\n"
				<< "return code: '" << static_cast<int>(code_) << "'\n"
				<< "contentType_: '" << contentType_ << "'\n"
				<< "contentLength: '" << contentLength_ << "'\n"
				<< "body_: '" << body_ << "'\n";

	std::cout << BRIGHT_BLUE "END response object print:" << RESET << "\n";

}
