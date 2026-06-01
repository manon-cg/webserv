#include "HTTPResponse.hpp"
#include "HTTPExecute.hpp"
#include "HTTPParser.hpp"
#include "HTTPRules.hpp"
#include "colors.hpp"
#include <fstream>
#include <sstream> // for stringstream
#include <bits/stdc++.h>

/** Default constructor */
HTTPResponse::HTTPResponse()
{
}

/** Construct a HTTPResponse object out of a HTTPParser object. */
HTTPResponse::HTTPResponse(const HTTPExecute& execute) :
	filepath_(execute.getTargetPath()),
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
	if (extraBody != "")
		page_content += "<p>" + extraBody + "</p>\n";
	page_content += "</h1>\n<img src=\"https://http.cat/images/";
	page_content += std::to_string(toInt(code_));
	page_content += ".jpg\" alt=\"http.cat error\" width=\"750\" height=\"600\">";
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
bool HTTPResponse::grabConfigDefinedPage()
{
	// TODO: REPLACE WITH error_pages_ from object when it has been passed correctly:
	// after we know what the constructors're gonna look like
	// TODO: make sure we're grabbing the correct one (server or location), depending
	// on if we're in a location or not.
	auto it = error_pages_.find(toInt(code_));
	if (it != error_pages_.end())
	{
		std::filesystem::path page_path = std::filesystem::relative(it->second, "/");
		if (!std::filesystem::exists(page_path)) return false;
		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail()) return false;
		std::string line;
		while (std::getline(page_file, line)) body_ += line += "\n";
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
	if (grabConfigDefinedPage()) return 0;

	std::string extra_body_content;
	switch (code_)
	{
		case EHTTPStatusCode::BAD_REQUEST:
			extra_body_content = "This is where we'd write WHY the request failed (what info was invalid/missing?)";
			break;
		default: break;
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
	// std::cout << "Made it through 'isdocumentresponse'!\n";

	while (std::getline(cgiStream, line))
	{
		// std::cout << "LINE: " << line << "\n";
		const std::size_t colon_pos = line.find(':');
		if (colon_pos == std::string::npos)
			break ;
		std::string field_name = line.substr(0, colon_pos);
		std::string field_value = line.substr(colon_pos + 1);

		// TODO: if name contains spaces: INVALID -> if this is not checked by isdocumentresponse yet
		ft::trimSpace(field_value);
		// std::cout << "NAME: '" << field_name << "' & content '" << field_value << "'\n";
		if (cgi_headers_.find(field_name) != cgi_headers_.end())
		{
			std::cerr << "ERROR: CGI response contains multiple headers for " << field_name << ".\n";
			return -1;
		}
		cgi_headers_.insert({field_name, field_value});
	}
	if (line == "\r")
	{
		// std::cout << "rest of the file will be body!\n";
		const std::size_t double_clrf_pos = cgi_response_.find("\r\n\r\n");
		if (double_clrf_pos == std::string::npos)
			cgi_body_ = "";
		else
			cgi_body_ = cgi_response_.substr(double_clrf_pos);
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
	// if (was_cgi_) // TODO: change this to checking was_cgi_ instead when implemented
	if (cgi_response_.length() > 0)
	{
		std::cerr << "Watch out! CGI response not fully implemented.\n";
		if (buildCgiResponse() == -1)
			response_ = "NO!!!!!!!!!!!!!!!\n";
		return 0;
	}
	else
	{
		// std::cout << "Current body: " << body_ << "\n";
		buildResponseBody();
		content_length_ = body_.length();
	}

	response_ = http_version_ + ' ' + toString(code_) + "\r\n" + "Date: " + http::generateIMFFixdate() + "\r\n"
			  + "Content-Length: " + std::to_string(content_length_) + "\r\n";
	if (content_length_ != 0) response_ += "Content-Type: " + content_type_ + "\r\n";

	/** Starts with codes that have headers for date, content-type and content-length */
	switch (code_)
	{
		case EHTTPStatusCode::CREATED:
			response_ += "Location: " + created_post_ + "\r\n";
			// TODO: does not contain full path yet; implement -> either here or
			// in execute when setting up created_post_
			break;
		case EHTTPStatusCode::METHOD_NOT_ALLOWED:
			response_ += "Allow: ";
			for (std::size_t idx = 0; idx < allowed_methods_.size(); idx += 1)
			{
				if (idx > 0) response_ += ", ";
				response_ += allowed_methods_[idx];
			}
			response_ += "\r\n";
			break;
		case EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE:
			// TODO: use an Accept-Post header: application/json; charset=UTF-8
			break;
		default: break;
	}
	if (code_ != EHTTPStatusCode::NO_CONTENT)
	{
		response_ += "\r\n" + body_ + "\r\n"; // TODO: check if all options need a body
	}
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
	std::string ext = p.extension().string();

	// std::cout << "extension is " << ext << std::endl;
	auto it = http::extension_to_mime_map.find(ext);
	if (it != http::extension_to_mime_map.end()) return std::string(it->second);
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
			  << "contentLength: '" << content_length_ << "'\n"
			  << "body_: '" << body_ << "'\n";

	std::cout << BRIGHT_BLUE "END response object print:" << RESET << "\n";
}