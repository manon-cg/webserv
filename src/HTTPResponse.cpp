#include "HTTPResponse.hpp"
#include "Client.hpp"
#include "HTTPParser.hpp"
#include "Config.hpp"
#include "colors.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <sys/socket.h>
#include <bits/stdc++.h>
#include <charconv>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <sstream> // for stringstream
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <wait.h>
#include "logger.hpp"

/** Checks the request target provided by parser, and checks if it contains a
 * query string or not. Stores the request_target_ and query_string_ separately
 * if so.
 */
void	HTTPResponse::storeQueryString(std::string_view total_target)
{
	std::size_t questionmark_pos = total_target.find('?');
	if (questionmark_pos == std::string_view::npos)
		request_target_ = total_target;
	else
	{
		query_string_ = total_target.substr(questionmark_pos + 1);
		request_target_ = total_target.substr(0, questionmark_pos);
	}
}


/** Construct a HTTPResponse object out of a HTTPParser object. */
HTTPResponse::HTTPResponse(HTTPParser* parser, std::string clientAddress)
{
	logger::trace("Response constructor");
	// grab from parser
	valid_location_ = parser->getValidLocation();
	if (valid_location_)
		request_location_ = parser->getLocation();
	server_idx_ = parser->getServerIdx();
	storeQueryString(parser->getRequestTarget());
	status_code_from_parser_ = parser->getStatusCode();
	e_status_code_ = status_code_from_parser_; // TODO: this can be handled
	// a little differently if we want to have a separate route for response construction
	// based on status_code_?
	request_method_ = parser->getMethod();
	request_body_ = parser->getMessageBody();
	request_field_line_map_ = parser->getFieldLineMap();
	request_field_line_ = parser->getFieldLine();
	request_content_length_ = parser->getContentLength();

	// grab from client
	client_address_ = clientAddress;

	logger::debug("Created response with request_target_: ", request_target_);
}

HTTPResponse::HTTPResponse()
{

}

/** Creates a HTML page containing the status code and message, to be used
 * as the body for a response. TODO: instead of return string, we could
 * store the error pages as response_body_?
 */
std::string HTTPResponse::buildGenericErrorPage(std::string extraBody)
{
	std::string page_content = "<!DOCTYPE html>\n<html>\n<body>\n<h1>";
	page_content += toString(e_status_code_);
	if (extraBody != "")
		page_content += "<p>" + extraBody + "</p>\n";
	page_content += "</h1>\n<img src=\"https://http.cat/images/";
	page_content += std::to_string(toInt(e_status_code_));
	page_content += ".jpg\" alt=\"http.cat error\" width=\"750\" height=\"600\">";
	page_content += "</body>\n</html>\n";
	return page_content;
}

/** Store the content of the page listed in the config file as corresponding
 * to the status code in body_. Return true if done successfully, false if
 * there was no page listed or if the file doesn't exist/open.
 */
bool HTTPResponse::grabConfigDefinedPage()
{
	std::map<int, std::string>         error_pages_;
	if (valid_location_)
		error_pages_ = request_location_.getErrorPages();
	else
		error_pages_ = Config::serverVec_[server_idx_].getErrorPages();

	auto it = error_pages_.find(toInt(e_status_code_));
	if (it != error_pages_.end())
	{
		std::filesystem::path page_path = std::filesystem::relative(it->second, "/");
		if (!std::filesystem::exists(page_path)) return false;
		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail()) return false;
		std::string line;
		while (std::getline(page_file, line)) body_ += line += "\n";
		error_page_file_path_ = page_path;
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
	if (response_body_.length() > 0)
	{
		logger::debug("Body already exists.");
		body_ = response_body_;
		return 0;
	}
	if (grabConfigDefinedPage())
	{
		content_type_ = getContentType();
		return 0;
	}

	std::string extra_body_content;
	switch (e_status_code_)
	{
		case EHTTPStatusCode::BAD_REQUEST:
			extra_body_content = "This is where we'd write WHY the request failed (what info was invalid/missing?)";
			break;
		default: break;
	}
	body_ = buildGenericErrorPage(extra_body_content);
	content_type_ = "text/html";
	return 0;
}

/** Function that takes the existing CGI output, parses it to check which
 * headers / status code it already contains, and stores a proper complete
 * response in the response_ variable.
 *
 * TODO: there are probably situations of CGI failure where we would skip this
 * and just serve an error page instead. Make sure that's properly led to in buildResponse()
 * TODO: if this stays one function, cgi_headers & cgi_body don't need to be class vars
 */
int HTTPResponse::buildCgiResponse(Client& activeClient)
{
	std::stringstream cgiStream(activeClient.getCGIResponse());
	std::string line;

	// if (!HTTPRules::isDocumentResponse(cgi_output_))
	// {
	// 	std::cerr << "ERROR: cgi response not well-formatted\n";
	// 	return -1;
	// }
	// std::cout << "Made it through 'isdocumentresponse'!\n";

	std::cout << "cgiStream holds : " << cgiStream.str() << std::endl;
	while (std::getline(cgiStream, line))
	{
		// std::cout << "LINE: '" << line << "'\n";
		const std::size_t colon_pos = line.find(':');
		if (colon_pos == std::string::npos)
		{
			// std::cerr << "breaking after not finding :!\n";
			break;
		}
		std::string field_name = line.substr(0, colon_pos);
		std::string field_value = line.substr(colon_pos + 1);
		field_value = ft::trim(field_value, " \n\t\r\v\f");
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
		const std::size_t double_clrf_pos = activeClient.getCGIResponse().find("\r\n\r\n");
		if (double_clrf_pos == std::string::npos)
			cgi_body_ = "";
		else
			cgi_body_ = activeClient.getCGIResponse().substr(double_clrf_pos);
	}
	else
	{
		// std::cerr << "line contains: '" << line << "'\n";
		std::cerr << "Invalid CGI response!\n";
		return -1; // TODO: decide what to do with invalid cgi responses outside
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
	for (auto& header : cgi_headers_)
	{
		if (header.first != "status" && header.second != "") // case insensitive!
			response_ += header.first + ": " + header.second + "\r\n";
	}
	// then the body
	response_ += "\r\n";
	response_ += cgi_body_; // does this need another \r\n at the end?
	return 0;
}

/** Create a response_ string from the other variables stored in the object.
 * TODO: check if anything can break? if not -> void return
 */
int HTTPResponse::buildResponse(Client& activeClient)
{
	// code_ = EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED; // hardcoding for tests
	logger::debug("Generate response with: ", toString(e_status_code_));
	std::size_t	content_length_;

	// step 1: generate the correct body (for use in header variables)
	if (was_cgi_)
	{
		std::cerr << "Watch out! CGI response not fully implemented.\n";
		if (buildCgiResponse(activeClient) == -1) response_ = "NO!!!!!!!!!!!!!!!\n";
		return 0;
	}
	else
	{
		// std::cout << "Current body: " << body_ << "\n";
		buildResponseBody();
		content_length_ = body_.length();
	}

	response_ = http_version_ + ' ' + toString(e_status_code_) + "\r\n" + "Date: " + http::generateIMFFixdate()
			  + "\r\n" + "Content-Length: " + std::to_string(content_length_) + "\r\n";
	// TODO: content_type_ is sometimes empty. make sure we define it everywhere.
	if (content_length_ != 0) response_ += "Content-Type: " + content_type_ + "\r\n";
	std::vector<std::string> allowed_methods_; // TODO: if we need it somewhere else, might still be more practical to store allowed_methods_ as class variable early on. if not, keep like this.

	/** Starts with codes that have headers for date, content-type and content-length */
	switch (e_status_code_)
	{
		case EHTTPStatusCode::CREATED:
			response_ += "Location: " + created_post_ + "\r\n";
			// TODO: does not contain full path yet; implement -> either here or
			// in execute when setting up created_post_
			break;
		case EHTTPStatusCode::METHOD_NOT_ALLOWED:
			response_ += "Allow: ";
			if (valid_location_)
				allowed_methods_ = request_location_.getMethods();
			else
				allowed_methods_ = Config::serverVec_[server_idx_].getMethods();
			for (std::size_t idx = 0; idx < allowed_methods_.size(); idx += 1)
			{
				if (idx > 0) response_ += ", ";
				response_ += allowed_methods_[idx];
			}
			response_ += "\r\n";
			break;
		case EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE:
			{
				response_ += "Accept-Post: ";
				std::size_t idx = 0;
				for (auto mime_type : http::supported_content_types)
				{
					if (idx > 0)
					{
						response_ += ", ";
					}
					response_ += mime_type;
					idx += 1;
				}
				response_ += "\r\n";
			}
			break;
		default: break;
	}
	if (e_status_code_ != EHTTPStatusCode::NO_CONTENT)
	{
		response_ += "\r\n" + body_ + "\r\n";
	}
	// printResponse(); // debugging
	return 0;
}

/* Getters */
std::string HTTPResponse::getResponse() const
{
	return response_;
}

/** Returns content type based on error_page_file_path_ extension. */
std::string HTTPResponse::getContentType() const
{
	std::filesystem::path p(error_page_file_path_);
	std::string ext = p.extension().string();

	// std::cout << "extension is " << ext << std::endl;
	auto it = http::extension_to_mime_map.find(ext);
	if (it != http::extension_to_mime_map.end()) return std::string(it->second);
	return ("text/plain");
}

/** Returns content type based on extension. */
std::string HTTPResponse::getContentTypeFromExtension(std::string_view extension) const
{
	auto it = http::extension_to_mime_map.find(extension);
	if (it != http::extension_to_mime_map.end()) return std::string(it->second);
	return ("text/plain");
}

/* Debugging */
void HTTPResponse::printResponse()
{
	std::cout << BRIGHT_BLUE "Response object print (INCOMPLETE CURRENTLY):" << RESET << "\n";

	std::cout << "http_version_: " << http_version_ << "\n"
			//   << "field_line_: " << parser_->getFieldLine() << "\n"
			//   << "method: " << static_cast<int>(parser_->getMethod()) << "\n"
			//   << "return code: '" << static_cast<int>(parser_->getStatusCode()) << "'\n"
			  << "contentType_: '" << getContentType() << "'\n"
			//   << "contentLength: '" << parser_->getContentLength() << "'\n"
			  << "body_: '" << body_ << "'\n";

	std::cout << BRIGHT_BLUE "END response object print:" << RESET << "\n";
}

/** Returns true if e_method is allowed in the server or location. */
bool HTTPResponse::checkIfMethodAllowed(EMethod e_method)
{
	// turn e_method into string
	std::string methodString = toString(e_method);

	logger::debug("Method: ", methodString);

	// (void)Config::serverVec_[server_idx_].getMethods().begin();

	// try to find method in allowed_methods_ vector
	auto it = std::find(Config::serverVec_[server_idx_].getMethods().begin(), Config::serverVec_[server_idx_].getMethods().end(), methodString);
	// std::cout << "checked metohd\n";
	return it != Config::serverVec_[server_idx_].getMethods().end();
	// return true;
}

/** Updates the request_target_ variable by removing the location name from
 * it, since we will be adding the location-specific root there instead.
 */
void HTTPResponse::updateRequestTarget(std::string locationName)
{
	request_target_.erase(0, locationName.length());
}

/** Checks which method is to be executed, determine if it is allowed in this
 * server or location, and if so execute it. */
void HTTPResponse::executeRequest(std::string activeDirectory, EMethod e_method, Client& activeClient)
{
	// TODO: add a check to see if the parser already set a status code!
	// if so: probably don't need to try execution
	if (http::error_status_codes.contains(e_status_code_)) return;
	if (!checkIfMethodAllowed(e_method))
	{
		e_status_code_ = EHTTPStatusCode::METHOD_NOT_ALLOWED;
		return;
	}
	logger::trace("Checking valid locations");
	if (valid_location_)
	{
		activeDirectory = request_location_.getRoot();
		std::cout << "replaced active dir with: " << activeDirectory << "\n";
		// std::cout << "GETTING ROOT: " << request_location_->getRoot() << "\n";
		// std::cout << "GETTING NAME: " << request_location_->getName() << "\n";
		updateRequestTarget(request_location_.getName());
		std::cout << "request target is now: '" << request_target_ << "'\n";
	}
	logger::trace("Checking activeDirectory");
	if (activeDirectory.compare("/")) activeDirectory = std::filesystem::relative(activeDirectory, "/");
	switch (e_method)
	{
		case EMethod::GET:
			logger::trace("ExecuteRequest found: GET");
			handleGET(activeDirectory, activeClient);
			break;
		case EMethod::HEAD: break;
		case EMethod::POST:
			logger::trace("ExecuteRequest found: POST");
			handlePOST(activeDirectory, activeClient);
			break;
		case EMethod::DELETE:
			logger::trace("ExecuteRequest found: DELETE");;
			handleDELETE(activeDirectory);
			break;
		default: break;
	}
}

std::string HTTPResponse::getResponseBody() const
{
	return response_body_;
}

std::filesystem::path HTTPResponse::getTargetPath() const
{
	return target_path_;
}

/**
 * TODO: things to figure out for proper GET handling
 * > check if the request has a field with ....?
 * > if path listed is folder instead of file, do we check index.html & index.htm files within that folder?
 * > find a way to guess content type so we can have a content-type header in the response
 * > if request has an 'accept' header, we need to check if the response is allowed
 * > find a way to pass environmental variables to CGI
 *
 */
/** Function during execution if the method is GET. Add a return value later. */

/** TODO: split between handledirget and handledirpost? */
HTTPResponse::EHandleDirReturn HTTPResponse::handleDirectory(std::string activeDirectory)
{
	logger::info("handleDirectory begin");
	std::filesystem::path fullDir;
	if (request_target_ != "/")
	{
		fullDir = std::filesystem::path(activeDirectory) / std::filesystem::path(request_target_);
	}
	else
		fullDir = std::filesystem::path(activeDirectory);
	logger::debug("Targeted directory: ", fullDir);
	logger::debug("Active directory: ", activeDirectory);
	if (!std::filesystem::exists(fullDir))
	{
		std::cout << "directory not found!\n";
		// target_path_ = "www/defaulterror.html";
		e_status_code_ = EHTTPStatusCode::NOT_FOUND;
		// store other stuff we need for response? or will this be enough for the response builder?
		return EHandleDirReturn::NONE_AVAILABLE;
	}
	else
	{
		// if there's a file with the name defined as index in config file, use that
		std::string index_file;
		if (valid_location_)
			index_file = request_location_.getIndex();
		else
			index_file = Config::serverVec_[server_idx_].getIndex();
		std::filesystem::path fullPath = fullDir / index_file;
		logger::debug("Looking for File: ", index_file);
		if (std::filesystem::exists(fullPath))
		{
			target_path_ = fullPath.string();
			logger::debug("Target path: ", target_path_);
			return EHandleDirReturn::STORED_FILE;
		}

		// if that file doesn't exist, see if autoindex is on
		bool auto_index_;
		if (valid_location_) auto_index_ = request_location_.getAutoIndex();
		else
			auto_index_ = Config::serverVec_[server_idx_].getAutoindex();
		std::cout << "autoindex: " << auto_index_ << "\n";
		if (auto_index_)
		{
			std::cout << "going to gen autoindex\n";
			generateAutoIndex(fullDir); // return val for possible errors?
			content_type_ = "text/html";
			std::cout << "content type set to text/html\n";
			// TODO: set contenttype to text/html
			return EHandleDirReturn::STORED_AUTOINDEX;
		}

		// if neither of those, see if the standard names exist? or skip this part?
		std::array<std::string, 3> index_files = {"index.html", "index.htm", "index.txt"};
		for (const auto& index : index_files)
		{
			fullPath = fullDir / index;
			if (std::filesystem::exists(fullPath))
			{
				target_path_ = fullPath.string();
				return EHandleDirReturn::STORED_FILE;
			}
		}

		// if none of those, 404? TODO: check that this is passed on outside
		e_status_code_ = EHTTPStatusCode::NOT_FOUND;
		logger::info("handleDirectory end");
		return EHandleDirReturn::NONE_AVAILABLE;
	}
}

void HTTPResponse::handleGET(std::string activeDirectory, Client& activeClient)
{
	logger::info("handleGet Start");
	logger::trace("From handleGet trying to GET: ", request_target_);

	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	logger::debug("Extension found: ", target_extension);
	if (target_extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().size()
		&& (request_location_.getCgiTypes()[target_extension] != ""))
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		logger::debug("cgi path: ", cgi_path_);
		was_cgi_ = true;
		handleGetCgi(activeDirectory, activeClient);
		ft::freeArrayContent(cgi_commands_);
		return;
	}
	EHandleDirReturn returnVal = EHandleDirReturn::STORED_FILE;
	if (request_target_.back() == '/') // requested resource is a directory
	{
		returnVal = handleDirectory(activeDirectory); // UNCLIPPED
		if (returnVal == EHandleDirReturn::NONE_AVAILABLE) return;
	}
	else
	{
		target_path_ =  std::filesystem::path(activeDirectory) / request_target_;
		logger::debug("Request target: ", request_target_);
		logger::debug("Target path: ", target_path_);
	}
	if (returnVal == EHandleDirReturn::STORED_AUTOINDEX)
	{
		return; // with a code to demonstrate we have a response body now
	}

	logger::debug("Opening: ", target_path_);

	if (!std::filesystem::exists(target_path_))
	{
		std::cerr << "ERROR (remove message): GET request file not opened\n";
		e_status_code_ = EHTTPStatusCode::NOT_FOUND;
		return;
	}
	std::ifstream infile;
	infile.open(target_path_);
	if (infile.fail())
	{
		e_status_code_ = EHTTPStatusCode::FORBIDDEN; // or NOT_FOUND if we want privacy
		return;
	}
	std::string line;
	while (std::getline(infile, line)) response_body_ += line += "\n";
	// check success of creating body? in case we need to change the status code from SUCCESS
	infile.close();

	// TODO: not important, but response_body_ will sometimes print stuff that wrecks the terminal output
	// Remove later or fix the issue.
	// std::cout << "resopnsebody at the end of GET: " << "\n";

	// store content type for response header
	std::string extension = ft::getFileExtension(target_path_.string());
	content_type_ = getContentTypeFromExtension(extension);
	logger::info("handleGet End");
}

/** Execute POST requests - currently specifically for CGI tests, but should
 * include checks to see if we need CGI at all.
 */
void HTTPResponse::handlePOST(std::string activeDirectory, Client& activeClient) noexcept
{
	std::cout << "Body from request to be passed: '" << request_body_ << "'\n";
	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	if (target_extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().size()
		&& request_location_.getCgiTypes().find(target_extension) != request_location_.getCgiTypes().end())
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		std::cout << "stored cgi path: " << cgi_path_ << "\n";
		was_cgi_ = true;
		handlePostCgi(activeDirectory, activeClient);
		ft::freeArrayContent(cgi_commands_);
		return;
	}
	std::cout << "handlePOST non-cgi time (not doing anything yet)\n";

	std::string upload_path_ = Config::serverVec_[server_idx_].getUploadPath();
	// overwrite upload_path with the one from location if relevant
	// if (valid_location_) upload_path_ = request_location_.getUploadPath();

	upload_path_ = std::filesystem::relative(upload_path_, "/"); // clip / off the path
	std::cout << "upload path: " << upload_path_ << "\n";
	// check if upload_path folder exists in case there needs to be an error
	if (!std::filesystem::exists(upload_path_))
	{
		std::cerr << "upload path not found!\n";
		e_status_code_ = EHTTPStatusCode::NOT_FOUND; // or diff error?
		// other response stuff stored?
		return;
	}
	// extension can be based on the file type passed by request header
	// bad request is already triggered by parser if there's no content type
	std::string_view content_type = request_field_line_map_.at("content-type")[0];
	std::string_view new_file_extension = getExtensionFromType(content_type);

	// generate new file with 16 random characters as title
	std::string file_name = ft::generateString(16);
	std::cout << "filename: " << file_name << "\n";

	// TODO: currently default just makes .txt, but we could implement some kind of
	// unsupported media type thing?
	std::cout << "going to make a post with type: " << content_type << " and extension " << new_file_extension << "\n";
	file_name += new_file_extension;
	// TODO: create some kind of list of existing filenames so we never get the
	// same one twice? Or create some kind of while loop that keeps generating file names
	// until success?
	std::filesystem::path new_file_path = std::filesystem::path(upload_path_) / file_name;
	if (std::filesystem::exists(new_file_path))
	{
		std::cerr << "File name you're trying to create already exists!\n"; //CGI event
		// TODO: instead of exiting here, try to find another name.
		// theoretically someone could try to create 6 * 10^27 files? but we'd have different problems.
		e_status_code_ = EHTTPStatusCode::IM_A_TEAPOT;
		return;
	}
	std::ofstream outfile;
	outfile.open(new_file_path);
	if (outfile.fail())
	{
		std::cerr << "File name you're trying to create didn't open!\n";
		e_status_code_ = EHTTPStatusCode::IM_A_TEAPOT; // which error would this be?
		return;
	}
	// content of the file should be the entire body
	// std::cout << "going to write into file!!!: " << request_body_ << "\n";
	outfile << request_body_;
	// TODO: any other relevant info from headers that should be put in the file?
	created_post_ = new_file_path; /* if possible, prefix with 'localhost:8080/' equivalent
									* could get it from parser (hostname + port), or directly from server (client?)
									* if the new structure allows it.
									*/
	e_status_code_ = EHTTPStatusCode::CREATED;
}

/** Checks if the CGI target_path_ contains extra PATH_INFO. If so, stores that
 * separately and takes that away from target_path_. If not, target_path_ stays
 * the same.
 */
void	HTTPResponse::storeTargetPathAndInfo()
{
	const std::size_t dot_pos = request_target_.find_last_of('.');
	std::string post_dot = std::string(request_target_.substr(dot_pos));

	// beyond the extension there could be extra PATH_INFO to be removed
	const std::size_t slash_pos = post_dot.find_first_of('/');
	if (slash_pos == std::string_view::npos)
	{
		target_path_ = request_target_.substr(1);
	}
	else
	{
		target_path_ = request_target_.substr(1, slash_pos + dot_pos - 1);
		// path_info_ = post_dot.substr(slash_pos);
		path_info_ = post_dot.substr(slash_pos + 1);
	}
}

/** Executes a CGI get request. */
void HTTPResponse::handleGetCgi(std::string activeDirectory, Client& activeClient)
{
	std::cout << "active dir: " << activeDirectory << "\n";
	storeTargetPathAndInfo();
	std::cout << "target path: " << target_path_ << "\n";
	std::cout << "path_info_ " << path_info_ << "\n";

	// TODO: implement epoll with these pipes
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1)
	{
		std::cerr << "Error: pipe() failed in GET handler.\n";
		// return error
		// store status code? or do that outside?
		return ;
	}


	generateEnv();
	for (auto i : envp_vec_)
	{
		std::cout << i << std::endl;
	}

	// std::cout << "trying to get target path '" << target_path_ << "' from cgi path '"
	// 			<< cgi_path_ << "'\n";

	pid_t pid = ::fork();

	if (pid == 0)
	{
		std::cout << BRIGHT_PURPLE "\n\nIn handleGET child process!\n\n" RESET;

		// chdir into the active directory so CGI is run in the correct directory
				// set pipes
		close(sv[0]);
		dup2(sv[1], STDOUT_FILENO);
		close(sv[1]);
		ft::printCwd();
		if (::chdir((activeDirectory).c_str()) < 0)
		{
			std::cerr << "Debug: chdir failed.\n";
			// set status code outside?
			exit(1);
		}
		ft::printCwd();
		// find another way to make the inputs so we don't malloc stuff
		char *cmds[3];

		cmds[0] = strdup(cgi_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;
		if (::execve(cgi_path_.c_str(), cmds, getEnvp().data()) < 0)
		{
			std::cerr << "DEBUG: execve fail\n" << cmds[0] << " : " << cmds[1] << std::endl;
			perror("execve");
			::exit(1); // find a way to store the error code in parent
		}
	}
	else
	{
		//::wait(NULL);
		// // print what was put in stdout by the child process
		// std::string childContent;
		// if (readFromPipe(sv[0], childContent) < 0)
		// {
		// 	std::cerr << "handleGET read fail!\n";
		// 	return ; // error code!
		// }
		// std::cout << "CHILD CONTENT: '" << childContent << "'\n";
		// // store response
		// // cgi.setCgiResponse(childContent);
		// cgi_response_ = childContent;

		/**
		from subj "If no content_length is returned from the CGI,
		EOF will mark the end of the returned data."

		i think we should probably read the entire thing since we don't know
		when body starts? and then figure it out on parsing
		*/
		close(sv[1]);
		activeClient.configureCgi(sv[0], pid, std::chrono::steady_clock::now());
		activeClient.setStatusProcessing();
		return;
	}
}

/** Executes a CGI post request. */
void HTTPResponse::handlePostCgi(std::string activeDirectory, Client& activeClient)
{
	// Since we're changing directory inside child process, the path to
	// execute can just be the request_target_ minus /.
	std::cout << "active dir: " << activeDirectory << "\n";

	storeTargetPathAndInfo();
	std::cout << "target path: " << target_path_ << "\n";
	std::cout << "path_info_ " << path_info_ << "\n";


	int	sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv))
	{
		std::cerr << "it broke creating the socketpair\n";
	}
	// int input_pipe[2];
	// int output_pipe[2];
	// if (pipe(input_pipe) == -1)
	// {
	// 	std::cerr << "Error: pipe() failed in CGI POST handler.\n";
	// 	return ; // return error
	// }
	// if (pipe(output_pipe) == -1)
	// {
	// 	std::cerr << "Error: pipe() failed in CGI POST handler.\n";
	// 	return ; // return error
	// }

	generateEnv();
	for (auto i : envp_vec_)
	{
		std::cout << i << "\n";
	}
	pid_t pid = fork();

	if (pid == 0)
	{
		// std::cout << BRIGHT_PURPLE "\n\nIn handlePOST child process!\n\n" << RESET;
		std::cout << "\n\nIn handlePOST child process!\n\n";

		close(sv[0]);
		dup2(sv[1], STDIN_FILENO);
		dup2(sv[1], STDOUT_FILENO);
		close(sv[1]);
		ft::printCwd();
		if (::chdir(activeDirectory.c_str()) < 0)
		{
			std::cerr << "Debug: chdir failed.\n";
			// set status code outside?
			exit(1);
		}
		ft::printCwd();
		// // dup2(output_pipe[0], STDIN_FILENO);
		// dup2(output_pipe[1], STDOUT_FILENO);
		// close(output_pipe[0]);

		// find another way to make the inputs so we don't malloc stuff
		std::cerr << "target_path_: " << target_path_ << "\n";
		std::cerr << "cgi_path: " << cgi_path_ << "\n";
		char *cmds[3];
		cmds[0] = strdup(cgi_path_.c_str());
		// cmds[1] = strdup(target_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;
		if (::execve(cmds[0], cmds, getEnvp().data()) < 0)
		{
			std::cerr << "Debug: execve failed\n";
			exit(1);
		}
	}
	else
	{
		close(sv[1]);
		// std::cout << "test: '" << getMessageBody().c_str() << "'\n";
		write(sv[0], request_body_.c_str(), request_body_.length());
		shutdown(sv[0], SHUT_WR);
		activeClient.configureCgi(sv[0], pid, std::chrono::steady_clock::now());
		activeClient.setStatusProcessing();
		// write(input_pipe[1], "hello", 5);
		//::close(sv[1]);

		//std::string childContent;
		// if (CGI::readFromPipe(sv[0], childContent) < 0)
		// {
		// 	std::cerr << "handlePOST read() fail!\n";
		// 	return ; // error code!
		// }
		//std::cout << "childContent = '" << childContent << "' END OF CHILD\n";
		// child content should be stored in response -> can contain headers & a body
		// cgi.setCgiResponse(childContent);
		/** for response builder, it seems more practical to store cgi response in execute
		object instead of cgi object */
		//response_body_ = childContent;

		return;
	}
	// maybe add a status code if fork fails?
}

void HTTPResponse::handleDELETE(std::string activeDirectory) noexcept
{
	std::cout << "Body from request to be passed: '" << request_body_ << "'\n";
	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	if (target_extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().size()
		&& request_location_.getCgiTypes().find(target_extension) != request_location_.getCgiTypes().end())
	{
		std::cout << "CGI Delete not implemented\n";
		// was_cgi_ = true;

		// cgi_path_ = request_location_.getCgiTypes()[target_extension];
		// std::cout << "stored cgi path: " << cgi_path_ << "\n";
		// handlePostCgi(activeDirectory);
		return;
	}
	target_path_ = activeDirectory + request_target_;
	std::cout << "Deleting target path: " << target_path_ << "\n";
	if (!std::filesystem::exists(target_path_))
	{
		std::cout << "File doesn't exist\n";
	}
	else if (std::filesystem::is_directory(target_path_))
	{
		std::cout << "Target is a directory\n";
		e_status_code_ = EHTTPStatusCode::FORBIDDEN; // ?
	}
	else if (access(activeDirectory.c_str(), W_OK) != 0)
	{
		std::cout << "Target Directory does not have write permissions\n";
		e_status_code_ = EHTTPStatusCode::FORBIDDEN; // ?
	}
	else
	{
		// check target against our unordered_map of file extensions and only
		// delete if it's in there? that way we won't get cpp files etc
		std::filesystem::remove(target_path_);
	}
}

/** DEBUGGING ONLY. TODO: remove when we're confident it all works, since
 * getcwd is not on the function list? or store it in utils somewhere
 */
void printCwd()
{
	char buffer[1024];
	if (::getcwd(buffer, 1024) != NULL)
	{
		std::cout << "Current working directory: " << buffer << "\n";
	}
	else
	{
		std::cerr << "Error getting current working directory"
				  << "\n";
	}
}

// /** Executes a CGI get request. */
// void HTTPResponse::handleGetCgi(std::string activeDirectory)
// {
// 	std::cout << "active dir: " << activeDirectory << "\n";

// 	target_path_ = std::filesystem::relative(request_target_, "/");
// 	std::cout << "target path: " << target_path_ << "\n";

// 	// TODO: implement epoll with these pipes
// 	int fds[2];
// 	if (pipe(fds) == -1)
// 	{
// 		std::cerr << "Error: pipe() failed in GET handler.\n";
// 		// return error
// 		// store status code? or do that outside?
// 		return;
// 	}

// 	generateEnv();
// 	// CGI cgi(*this);
// 	// cgi.generateEnv();
// 	// auto ret = cgi.getEnvpVec();

// 	// std::cout << "trying to get target path '" << target_path_ << "' from cgi path '"
// 	// 			<< cgi_path_ << "'\n";

// 	pid_t pid = ::fork();

// 	if (pid == 0)
// 	{
// 		std::cout << BRIGHT_PURPLE "\n\nIn handleGET child process!\n\n" RESET;

// 		// chdir into the active directory so CGI is run in the correct directory
// 		printCwd();
// 		if (::chdir(activeDirectory.c_str()) < 0)
// 		{
// 			std::cerr << "Debug: chdir failed.\n";
// 			// set status code outside?
// 			exit(1);
// 		}
// 		printCwd();

// 		// set pipes
// 		::dup2(fds[0], STDIN_FILENO);
// 		::dup2(fds[1], STDOUT_FILENO);

// 		// find another way to make the inputs so we don't malloc stuff
// 		char* cmds[3];

// 		cmds[0] = strdup(cgi_path_.c_str());
// 		cmds[1] = strdup(target_path_.c_str());
// 		cmds[2] = NULL;
// 		if (::execve(cgi_path_.c_str(), cmds, getEnvp().data()) < 0)
// 		{
// 			// TODO: if python tries to run a file that doesn't exist it stalls the whole thing
// 			//  will probably be solved by cgi timeout?
// 			std::cerr << "DEBUG: execve fail\n";
// 			::exit(1); // find a way to store the error code in parent
// 		}
// 	}
// 	else
// 	{
// 		::wait(NULL);
// 		std::string childContent;
// 		if (HTTPResponse::readFromPipe(fds[0], childContent) < 0)
// 		{
// 			std::cerr << "handleGET read fail!\n";
// 			return; // error code!
// 		}
// 		std::cout << "CHILD CONTENT: '" << childContent << "'\n";
// 		cgi_output_ = childContent;
// 		return;
// 	}
// }

// /** Executes a CGI post request. */
// void HTTPResponse::handlePostCgi(std::string activeDirectory)
// {
// 	// Since we're changing directory inside child process, the path to
// 	// execute can just be the request_target_ minus /.
// 	std::cout << "active dir: " << activeDirectory << "\n";
// 	// target_path_ = activeDirectory.substr(1) + request_target_;

// 	target_path_ = std::filesystem::relative(request_target_, "/");
// 	std::cout << "target path: " << target_path_ << "\n";

// 	int input_pipe[2];
// 	int output_pipe[2];
// 	if (pipe(input_pipe) == -1)
// 	{
// 		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
// 		return; // return error
// 	}
// 	if (pipe(output_pipe) == -1)
// 	{
// 		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
// 		return; // return error
// 	}

// 	generateEnv();
// 	// CGI cgi((*this));
// 	// cgi.generateEnv();
// 	// auto ret = cgi.getEnvpVec();
// 	// for (auto i : ret)
// 	// {
// 	// 	std::cout << i << "\n";
// 	// }

// 	// also we need to pass env somehow
// 	pid_t pid = fork();

// 	if (pid == 0)
// 	{
// 		// std::cout << BRIGHT_PURPLE "\n\nIn handlePOST child process!\n\n" << RESET;
// 		std::cout << "\n\nIn handlePOST child process!\n\n";

// 		printCwd();
// 		if (::chdir((activeDirectory).c_str()) < 0)
// 		{
// 			std::cerr << "Debug: chdir failed.\n";
// 			// set status code outside?
// 			exit(1);
// 		}
// 		printCwd();

// 		// set pipes
// 		dup2(input_pipe[0], STDIN_FILENO);
// 		close(input_pipe[1]);
// 		// dup2(output_pipe[0], STDIN_FILENO);
// 		dup2(output_pipe[1], STDOUT_FILENO);
// 		close(output_pipe[0]);

// 		// find another way to make the inputs so we don't malloc stuff
// 		std::cerr << "target_path_: " << target_path_ << "\n";
// 		std::cerr << "cgi_path: " << cgi_path_ << "\n";
// 		char* cmds[3];
// 		cmds[0] = strdup(cgi_path_.c_str());
// 		// cmds[1] = strdup(target_path_.c_str());
// 		cmds[1] = strdup(target_path_.c_str());
// 		cmds[2] = NULL;

// 		if (::execve(cmds[0], cmds, getEnvp().data()) < 0)
// 		{
// 			std::cerr << "Debug: execve failed\n";
// 			exit(1);
// 		}
// 	}
// 	else
// 	{
// 		::close(input_pipe[0]);
// 		// std::cout << "test: '" << getMessageBody().c_str() << "'\n";
// 		::write(input_pipe[1], request_body_.c_str(), request_body_.length());
// 		// write(input_pipe[1], "hello", 5);
// 		::close(input_pipe[1]);

// 		::wait(NULL);

// 		std::string childContent;
// 		if (HTTPResponse::readFromPipe(output_pipe[0], childContent) < 0)
// 		{
// 			std::cerr << "handlePOST read() fail!\n";
// 			return; // error code!
// 		}
// 		std::cout << "childContent = '" << childContent << "' END OF CHILD\n";
// 		// child content should be stored in response -> can contain headers & a body
// 		// cgi.setCgiResponse(childContent);
// 		cgi_output_ = childContent;

// 		return;
// 	}
// }

void HTTPResponse::generateEnv() noexcept
{
	envp_vec_.reserve(http::meta_variable_names.size());

	while (meta_variable_it_ != http::meta_variable_names.end())
	{
		std::string_view meta_variable = *meta_variable_it_++;

		std::string str(meta_variable);
		added_meta_variables_.insert(str);
		str += "=";

		if (http::hardcoded_meta_values.contains(meta_variable))
		{
			str += http::hardcoded_meta_values.find(meta_variable)->second;
		}
		else if (http::config_meta_values.contains(meta_variable))
		{
			str += generateEnvConfig(meta_variable);
		}
		else if (http::request_meta_values.contains(meta_variable))
		{
			str += generateEnvRequest(meta_variable);
		}
		else if (http::network_meta_values.contains(meta_variable))
		{
			str += generateEnvNetwork(meta_variable);
		}
		else if (http::unsupported_meta_values.contains(meta_variable))
		{
			; // Values of those meta variables will always be empty
		}

		envp_vec_.push_back(str);
	}

	generateEnvRemaining();

	envp_.reserve(envp_vec_.size() + 1);
	for (auto& env : envp_vec_)
	{
		envp_.push_back(env.data());
	}
	envp_.push_back(nullptr);
}

std::string HTTPResponse::generateEnvRequest(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REQUEST_METHOD")
	{
		return toString(request_method_);
	}
	else if (meta_variable == "QUERY_STRING")
		return query_string_;
	else if (meta_variable == "SCRIPT_NAME")
	{
		return request_target_; // TODO: or only part of it?
	}
	else if (meta_variable == "CONTENT_TYPE")
	{
		if (request_field_line_map_.find("Content-Type") == request_field_line_map_.end()) return {};

		return std::string(http::findHeaderValue(request_field_line_, "Content-Type"));
	}
	else if (meta_variable == "CONTENT_LENGTH")
	{
		char buf[20];
		auto [ptr, error_code] = std::to_chars(buf, buf + sizeof(buf), request_content_length_);
		return std::string(buf, ptr);
	}

	return {};
}

std::string HTTPResponse::generateEnvConfig(std::string_view meta_variable) noexcept
{
	// inline const std::unordered_set config_meta_values =
	// {
	// 	"PATH_INFO"sv,
	// 	"PATH_TRANSLATED"sv,
	// 	"SERVER_NAME"sv,
	// 	"SERVER_PORT"sv,
	// };
	if (meta_variable == "PATH_INFO")
		return path_info_;
	else if (meta_variable == "PATH_TRANSLATED")
	{
		return ("HTTP://" + Config::serverVec_[server_idx_].getHostname() +\
 ":" + std::to_string(Config::serverVec_[server_idx_].getListen()) + "/" + path_info_);
	}
	else if (meta_variable == "SERVER_NAME")
		return Config::serverVec_[server_idx_].getHostname();
	else if (meta_variable == "SERVER_PORT")
		return std::to_string(Config::serverVec_[server_idx_].getListen());

	return {};
}

std::string HTTPResponse::generateEnvNetwork(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REMOTE_ADDR")
	{
		return client_address_;
	}
	else if (meta_variable == "REMOTE_HOST")
	{
		return client_address_;
	}

	return {};
}

void HTTPResponse::generateEnvRemaining() noexcept
{
	for (const auto& field_line : request_field_line_map_)
	{
		std::string env_str = "HTTP_";

		std::string var_name(field_line.first);
		std::transform(var_name.begin(), var_name.end(), var_name.begin(), ft::toupper);
		ft::strreplace(var_name, "-", "_");

		if (http::meta_variable_names.contains(var_name)) continue;

		env_str += var_name + '=';
		env_str += field_line.second.front();
		for (std::size_t idx = 1; idx < field_line.second.size(); idx += 1)
		{
			env_str += ',';
			env_str += field_line.second[idx];
		}

		envp_vec_.push_back(env_str);
	}
}

/** Reads all input from pipe and stores in a string. Could be a general function? */
int HTTPResponse::readFromPipe(int fd, std::string& content)
{
	char readContent[READSIZE + 1];
	int readAmount = 0;
	// keep reading until no longer reaching readsize
	int readReturn = READSIZE;
	while (readReturn == READSIZE)
	{
		readReturn = ::read(fd, readContent, READSIZE);
		readContent[READSIZE] = '\0';
		if (readReturn < 0) return -1;
		content += readContent;
		readAmount++;
	}
	// cut off the final read if incomplete
	int actualSize = readAmount * READSIZE - (READSIZE - readReturn);
	content = content.substr(0, actualSize);
	return 0;
}

/** Returns an extension based on the content_type. Default .txt.
 * Inverse of getContentType from HTTPResponse. */
std::string_view HTTPResponse::getExtensionFromType(std::string_view content_type) const
{
	auto it = http::mime_to_extension_map.find(content_type);
	if (it != http::mime_to_extension_map.end()) return it->second;

	return ".txt";
}

/** Generate a HTML page containing an index page for the folder in folderName.
 * Stores the pages in response_body_.
 */
void HTTPResponse::generateAutoIndex(std::string folderName)
{
	std::cout << "generating autoindex for: " << folderName << "\n";

	std::string pageContent = "<!DOCTYPE html>\n<html>\n<body>\n";
	pageContent += "<h1>Autoindex " + folderName + "</h1>\n<p>\n<ul>\n";

	// open folder
	// returns a pointer to the first item in the directory with name
	DIR* dir;
	dir = opendir(folderName.c_str());
	if (!dir)
	{
		std::cerr << "Failed to open folder!\n";
		return; // store status code; more response stuff?
	}

	// keeps reading and storing in dirstruct, then storing the name in pageContent
	while (1)
	{
		struct dirent* dirstruct = readdir(dir);
		if (!dirstruct) break;
		pageContent += "<li>";
		pageContent += dirstruct->d_name;
		pageContent += "</li>\n";
	}

	// free dir created by opendir() -> free() is not in allowed functions
	closedir(dir);

	pageContent += "</ul>\n</p>\n</body>\n</html>\n";

	std::cout << BRIGHT_YELLOW "AUTOINDEX:\n" RESET;
	std::cout << pageContent;
	std::cout << BRIGHT_YELLOW "---------\nEND AUTOINDEX:\n" RESET;

	response_body_ = pageContent;
	return; // success
}

// /** Store string as cgi_output_ variable. */
// void	HTTPResponse::setCgiResponse(std::string str)
// {
// 	str = cgi_output_;
// }

std::string HTTPResponse::getRequestTarget() const
{
	return request_target_;
}

EHTTPStatusCode HTTPResponse::getStatusCode() const
{
	return e_status_code_;
}

std::string HTTPResponse::getCgiResponse() const
{
	return cgi_output_;
}

std::vector<std::string> HTTPResponse::getEnvpVec() const
{
	return envp_vec_;
}

std::vector<char*> HTTPResponse::getEnvp() const
{
	return envp_;
}

std::string HTTPResponse::getCreatedPost() const
{
	return created_post_;
}