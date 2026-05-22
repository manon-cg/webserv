#include "HTTPResponse.hpp"
#include "HTTPExecute.hpp"
#include "HTTPParser.hpp"
#include "HTTPRules.hpp"
#include "colors.hpp"
#include <iostream>
#include <fstream>
#include <sstream> // for stringstream
#include <bits/stdc++.h>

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
	created_post_ = execute.getCreatedPost();
}

/** Creates a HTML page containing the status code and message, to be used
 * as the body for a response. TODO: instead of return string, we could
 * store the error pages as response_body_?
 */
std::string HTTPResponse::buildGenericErrorPage(std::string extraBody)
{
	std::string page_content = "<!DOCTYPE html>\n<html>\n<body>\n<h1>";
	page_content += toString(code_);
	page_content += "</h1>\n<p>This is where we would put a cat picture.</p>\n";
	page_content += "<p>" + extraBody + "</p>\n";
	page_content += "</body>\n</html>\n";

	// std::cout << BRIGHT_YELLOW "ERROR PAGE GENERATED::\n" RESET;
	// std::cout << page_content;
	// std::cout << BRIGHT_YELLOW "---------\nEND PAGE:\n" RESET;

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
	// on if we're in a location or not.
	auto it = error_pages.find(toInt(code_));
	if (it != error_pages.end())
	{
		std::filesystem::path page_path = std::filesystem::relative(it->second, "/");
		if (!std::filesystem::exists(page_path))
			return false;
		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail())
			return false;
		std::string line;
		while (std::getline(page_file, line))
			body_ += line += "\n";
		filepath_ = page_path;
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

	std::string extra_body_content;
	switch (code_)
	{
		case EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED:
			extra_body_content = "This is where we would put a request identifier.";
			// A request identifier is contained in the response body for
			// illustration of a way that may help server administrators
			// narrow down the root cause of the problem
			break;
		case EHTTPStatusCode::INTERNAL_SERVER_ERROR:
			// "An identifier is contained in the response body for illustration of
			// a method that may help server administrators narrow down the root
			// cause of the problem"
			extra_body_content = "This is where we would put a request identifier.";
			break;
		case EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE:
			extra_body_content = "This is where we'd put WHICH header was too large.";
			break;
		case EHTTPStatusCode::FORBIDDEN:
			extra_body_content = "This is where we'd write why forbidden / which file?";
			break;
		case EHTTPStatusCode::BAD_REQUEST:
			extra_body_content = "This is where we'd write WHY the request failed (what info was invalid/missing?)";
			break;
		default:
			extra_body_content = "";
			break;
	}
	body_ = buildGenericErrorPage(extra_body_content);
	return 0;
}

/** Function that takes the existing CGI response, parses it to check which
 * headers / status code it already contains, and stores a proper complete
 * response in the response_ variable.
 * 
 * TODO: there are probably situations of CGI failure where we would skip this 
 * and just serve an error page instead. Make sure that's properly led to in buildResponse()
 * TODO: if this stays one function, cgi_headers & cgi_body don't need to be class vars
 */
int HTTPResponse::buildCgiResponse()
{
	std::stringstream cgiStream(cgi_response_);
	std::string line;

	// if (!HTTPRules::isDocumentResponse(cgi_response_))
	// {
	// 	std::cerr << "ERROR: cgi response not well-formatted\n";
	// 	return -1;
	// }

	while (std::getline(cgiStream, line))
	{
		std::cout << "LINE: " << line << "\n";
		const std::size_t colon_pos = line.find(':');
		if (colon_pos == std::string::npos)
			break ;
		std::string field_name = line.substr(0, colon_pos);
		std::string field_value = line.substr(colon_pos + 1);

		// TODO: if name contains spaces: INVALID
		ft::trimSpace(field_value);
		// std::cout << "NAME: '" << field_name << "' & content '" << field_value << "'\n";
		if (cgi_headers_.find(field_name) != cgi_headers_.end())
		{
			std::cerr << "ERROR: CGI response contains multiple headers for " << field_name << ".\n";
			return -1;
		}
		cgi_headers_.insert({field_name, field_value});
	}
	if (line == "")
	{
		// std::cout << "rest of the file will be body!\n";
		const std::size_t double_newl_pos = cgi_response_.find("\n\n");
		if (double_newl_pos == std::string::npos)
			cgi_body_ = "";
		else
			cgi_body_ = cgi_response_.substr(double_newl_pos);
	}
	else
	{
		std::cerr << "Invalid CGI response!\n";
		return -1; // decide what to do with invalid cgi responses outside
	}
	// check out "status" header -> use to build first line of the response
	auto it = cgi_headers_.find("status"); // case insensitive!!
	if (it != cgi_headers_.end())
		response_ = http_version_ + ' ' + cgi_headers_["status"] + "\r\n";
	else
	{
		// build non-cgi status line -> is there a reason for it not to be OK?
		response_ = http_version_ + ' ' + toString(EHTTPStatusCode::OK) + "\r\n";
	}
	// every other item: just print as is
	for (auto &header : cgi_headers_)
	{
		if (header.first != "status" && header.second != "") // case insensitive!
			response_ += header.first + ": " + header.second + "\r\n";
	}
	// then the body
	response_ += "\r\n";
	response_ += cgi_body_; // does this need another \r\n at the end?

	// there are some weird redirect type cgi responses as well, look at those too :(

	return 0;
}

/** Create a response_ string from the other variables stored in the object.
 * TODO: check if anything can break? if not -> void return
 */
int HTTPResponse::buildResponse()
{
	// code_ = EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED; // hardcoding for tests
	std::cout << "generating response with status " << toString(code_) << "\n";

	// step 1: generate the correct body (for use in header variables)	
	if (cgi_response_.length() > 0) // TODO: change this to checking was_cgi_ instead when implemented
	{
		buildCgiResponse();
		response_ = "NO!!!!!!!!!!!!!!!\n";
		std::cerr << "Watch out! CGI response not fully implemented.\n";
		return 0;
	}
	else
	{
		// std::cout << "Current body: " << body_ << "\n";
		buildResponseBody();
	}

	response_ = http_version_ + ' ' + toString(code_) + "\r\n";

	/** Starts with codes that have headers for date, content-type and content-length */
	switch (code_)
	{
		case EHTTPStatusCode::CREATED:
			response_ += "Location: " + created_post_ + "\r\n";
			// TODO: does not contain full path yet; implement -> either here or
			// in execute when setting up created_post_
		case EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED:
			[[fallthrough]];			
		case EHTTPStatusCode::INTERNAL_SERVER_ERROR:
			// "An identifier is contained in the response body for illustration of
			// a method that may help server administrators narrow down the root
			// cause of the problem"
			[[fallthrough]];
		case EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE:
			// no specific headers, but body will ideally contain WHICH header was too large
			[[fallthrough]];
		case EHTTPStatusCode::FORBIDDEN:
			// TODO: seems most logical to have a failure message in the body
			// this would require us to already have generated a body so we can grab
			// content-length & type here
		case EHTTPStatusCode::BAD_REQUEST:
			// reason for failure message in body
			[[fallthrough]];
		case EHTTPStatusCode::NOT_IMPLEMENTED:
			[[fallthrough]];
		case EHTTPStatusCode::IM_A_TEAPOT:
			[[fallthrough]];
		case EHTTPStatusCode::REQUEST_TIMEOUT:
			[[fallthrough]];
		case EHTTPStatusCode::CONTENT_TOO_LARGE:
			[[fallthrough]];
		case EHTTPStatusCode::URI_TOO_LONG:
			[[fallthrough]];	
		case EHTTPStatusCode::NOT_FOUND:
			[[fallthrough]];
		case EHTTPStatusCode::OK:
			response_ += "Content-Type: " + getContentType() + "\r\n"
					  + "Content-Length: " + std::to_string(body_.length()) + "\r\n"
					  + "Date: " + http::generateIMFFixdate() + "\r\n";
			break;
		case EHTTPStatusCode::NO_CONTENT: // does this inherently mean no response body ?
			response_ += "Date: " + http::generateIMFFixdate() + "\r\n";
			break;
		case EHTTPStatusCode::UNAUTHORIZED:
			response_ += "Date: " + http::generateIMFFixdate() + "\r\n";
			response_ += "WWW-Authenticate: <auth-scheme>\r\n"; // TODO: replace with actual auth scheme
			break;
		case EHTTPStatusCode::METHOD_NOT_ALLOWED:
			// add content-type / date / length as well?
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
	response_ += "\r\n" + body_ + "\r\n"; // TODO: check if all options need a body
	// printResponse(); // debugging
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
