#include "HTTPResponse.hpp"
#include "HTTPExecute.hpp"
#include "HTTPParser.hpp"
#include "colors.hpp"
#include <iostream>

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
	filepath_ = execute.getTargetPath();
	e_method_ = (execute.getMethod());
	field_line_ = (execute.getFieldLine());
	allowed_methods_ = (execute.getAllowedMethods());
	code_ = (execute.getStatusCode());
	body_ = (execute.getResponseBody());
	cgi_response_ = (execute.getCgiResponse());
	(void)was_cgi_; // TODO: copy from httpexecute when implemented
}

/** Creates a HTML page containing the status code and message, to be used
 * as the body for a response. TODO: instead of return string, we could
 * store the error pages as response_body_?
 */
std::string HTTPResponse::buildGenericErrorPage()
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

/** Store the content of the page listed in the config file as corresponding
 * to the status code in body_. Return true if done successfully, false if 
 * there was no page listed or if the file doesn't exist/open.
 */
bool	HTTPResponse::grabConfigDefinedPage()
{
	std::map<int, std::string> error_pages = {{404, "/www/defaulterror.html"}, {500, "/www/a_to_b.html"}};
	// TODO: REPLACE WITH error_pages_ from object when it has been passed correctly: 
	// after we know what the constructors're gonna look like
	// TODO: make sure we're grabbing the correct one (server or location), depending
	auto it = error_pages.find(toInt(code_));
	if (it != error_pages.end())
	{
		std::cout << "Error pages listed in map: " << it->second << "\n";

		std::filesystem::path page = std::filesystem::relative(it->second, "/");
		if (!std::filesystem::exists(page))
			return false;
		
		// open file -> if fail, just break out of it
		std::cout << "GOING TO OPEN & READ FILE " << page << "\n";
		// copy file contents into body
		// ??? store content_type somewhere? since it doesn't Have to be a html file

		return true;
	}
	return false;
}

/** Stores the correct response body in body_. Body can already be passed by execute,
 * be a specific status code error page passed in the config file, or built
 * by using the buildGenericErrorPage() function.
 */
int HTTPResponse::buildResponseBody()
{
	if (body_.length() > 0)
	{
		std::cout << "Body already exists.\n"; // this would happen in GET requests
		return 0;
	}
	if (grabConfigDefinedPage())
		return 0;

	buildGenericErrorPage(); // TODO: allow for passing relevant info into this error page?

	return 0;
}

/** Create a response_ string from the other variables stored in the object.
 * TODO: check if anything can break? if not -> void return
 */
int HTTPResponse::buildResponse()
{
	code_ = EHTTPStatusCode::NOT_FOUND; // hardcoding for tests
	std::cout << "generating response with status " << toString(code_) << "\n";

	// step 1: generate the correct body (for use in header variables)	
	if (cgi_response_.length() > 0) // TODO: change this to checking was_cgi_ instead when implemented
	{
		// TODO: replace with a parse CGI response function where we separately add headers & body
		body_ += cgi_response_;
		std::cerr << "Watch out! CGI response not fully implemented.\n";
	}
	else
	{
		std::cout << "Current body: " << body_ << "\n";
		buildResponseBody();

	}

	response_ = http_version_ + ' ' + toString(code_) + "\r\n";

	/** Starts with codes that have headers for date, content-type and content-length */
	switch (code_)
	{
		case EHTTPStatusCode::NOT_IMPLEMENTED:
			[[fallthrough]];
		case EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED:
			// A request identifier is contained in the response body for
			// illustration of a way that may help server administrators
			// narrow down the root cause of the problem
			[[fallthrough]];			
		case EHTTPStatusCode::INTERNAL_SERVER_ERROR:
			// "An identifier is contained in the response body for illustration of
			// a method that may help server administrators narrow down the root
			// cause of the problem"
			[[fallthrough]];
		case EHTTPStatusCode::IM_A_TEAPOT:
			[[fallthrough]];
		case EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE:
			// no specific headers, but body will ideally contain WHICH header was too large
			[[fallthrough]];
		case EHTTPStatusCode::REQUEST_TIMEOUT:
			[[fallthrough]];
		case EHTTPStatusCode::CONTENT_TOO_LARGE:
			[[fallthrough]];
		case EHTTPStatusCode::URI_TOO_LONG:
			[[fallthrough]];	
		case EHTTPStatusCode::FORBIDDEN:
			// TODO: seems most logical to have a failure message in the body
			// this would require us to already have generated a body so we can grab
			// content-length & type here
		case EHTTPStatusCode::BAD_REQUEST:
			// reason for failure message in body
			[[fallthrough]];
		case EHTTPStatusCode::NOT_FOUND:
			[[fallthrough]];
		case EHTTPStatusCode::OK:
			response_ += "Content-Type: " + getContentType() + "\r\n"
					  + "Content-Length: " + std::to_string(body_.length()) + "\r\n"
					  + "Date: " + http::generateIMFFixdate() + "\r\n";
			break;
		case EHTTPStatusCode::CREATED:
			response_ += "Content-Type: " + getContentType() + "\r\n";
			// must be locatable by the URL of the initiating request or
			// by the URL in the value of the Location header
			break;
		case EHTTPStatusCode::NO_CONTENT: // does this inherently mean no response body ?
			response_ += "Date: " + http::generateIMFFixdate() + "\r\n";
		case EHTTPStatusCode::UNAUTHORIZED:
			response_ += "Date: " + http::generateIMFFixdate() + "\r\n";
			response_ += "WWW-Authenticate: <auth-scheme>\r\n"; // TODO: replace with actual auth scheme
			break;
		case EHTTPStatusCode::METHOD_NOT_ALLOWED:
			// and type + length + maybe date ?
			response_ += "Allow: ";
			for (std::size_t idx = 0; idx < allowed_methods_.size(); idx += 1)
			{
				if (idx > 0)
					response_ += ", ";
				response_ += allowed_methods_[idx];
			}
			response_ += "\r\n";
			break;
		case EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE:
			// TODO: use an Accept-Post header: application/json; charset=UTF-8
			break;
		default:
			break;
	}
	response_ += "\r\n";

	// add body

	// 	// content type will return based on requested filepath, if filepath
	// 	// has no type: text/html

	// 	/** body grabbed from execute, which stores the response body it generates */
	// 	response_ += "\r\n" + body_ + "\r\n";


	// printResponse();
	return 0;
}

/* Getters */
std::string HTTPResponse::getResponse() const
{
	return response_;
}

/** Returns content type based on filepath_ extension. */
std::string HTTPResponse::getContentType() const
{
	std::filesystem::path p(filepath_);
	std::string           ext = p.extension().string();

	// std::cout << "extension is " << ext << std::endl;
	auto it = http::extension_to_mime_map.find(ext);
	if (it != http::extension_to_mime_map.end())
		return std::string(it->second);
	return ("text/plain");
}

/* Debugging */
void HTTPResponse::printResponse()
{
	std::cout << BRIGHT_BLUE "Response object print:" << RESET << "\n";

	std::cout << "http_version_: " << http_version_ << "\n"
			  << "field_line_: " << field_line_ << "\n"
			  << "method: " << static_cast<int>(e_method_) << "\n"
			  << "return code: '" << static_cast<int>(code_) << "'\n"
			  << "contentType_: '" << getContentType() << "'\n"
			  << "contentLength: '" << contentLength_ << "'\n"
			  << "body_: '" << body_ << "'\n";

	std::cout << BRIGHT_BLUE "END response object print:" << RESET << "\n";
}
