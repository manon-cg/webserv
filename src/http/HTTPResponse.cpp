#include "HTTPResponse.hpp"
#include "Client.hpp"
#include "Config.hpp"
#include "HTTPParser.hpp"
#include "logger.hpp"
#include <dirent.h>
#include <fstream>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h> // for chdir

/** Checks the request target provided by parser, and checks if it contains a
 * query string or not. Stores the request_target_ and query_string_ separately
 * if so.
 */
void HTTPResponse::storeQueryString(std::string_view total_target)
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
HTTPResponse::HTTPResponse(HTTPParser parser, std::string clientAddress)
{
	logger::trace("Response constructor");
	// grab from parser
	valid_location_ = parser.getValidLocation();
	if (valid_location_) request_location_ = parser.getLocation();
	server_idx_ = parser.getServerIdx();
	storeQueryString(parser.getRequestTarget());
	e_status_code_ = parser.getStatusCode();
	request_method_ = parser.getMethod();
	request_body_ = parser.getMessageBody();
	request_field_line_map_ = parser.getFieldLineMap();
	request_field_line_ = parser.getFieldLine();
	request_content_length_ = parser.getContentLength();

	// grab from client
	client_address_ = clientAddress;
}

HTTPResponse::HTTPResponse()
{
}

/** Store the content of the page listed in the config file as corresponding
 * to the status code in body_. Return true if done successfully, false if
 * there was no page listed or if the file doesn't exist/open.
 */
bool HTTPResponse::grabConfigDefinedPage()
{
	std::map<int, std::string> error_pages_;
	logger::debug("Checking to see if there's pre-defined pages");
	if (valid_location_)
		error_pages_ = request_location_.getErrorPages();
	else
		error_pages_ = Config::serverVec_[server_idx_].getErrorPages();

	auto it = error_pages_.find((int)e_status_code_);
	if (it != error_pages_.end())
	{
		std::filesystem::path page_path = it->second;
		if (page_path.c_str()[0] == '/') page_path = std::filesystem::relative(page_path, "/");
		try
		{
			if (!std::filesystem::exists(page_path))
			{
				logger::info("Cannot find: ", page_path);
				return false;
			}
		}
		catch(const std::exception& e)
		{
			logger::info("No permissions", page_path);
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			return false;
		}

		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail())
		{
			logger::info("Cannot open: ", page_path);
			return false;
		}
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
void HTTPResponse::buildResponseBody()
{
	if (response_body_.length() > 0)
	{
		logger::debug("Body already exists.");
		body_ = response_body_;
		return;
	}
	if (grabConfigDefinedPage())
	{
		content_type_ = getContentType();
		return;
	}
	if (e_status_code_ == EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED)
		extra_body_content_ = "This server only supports HTTP/1.1";
	body_ = ft::buildGenericErrorPage(e_status_code_, extra_body_content_);
	content_type_ = "text/html";
}

/** Function that takes the existing CGI output, parses it to check which
 * headers / status code it already contains, and stores a proper complete
 * response in the response_ variable.
 */
int HTTPResponse::buildCgiResponse(Client& activeClient)
{
	std::stringstream cgiStream(activeClient.getCGIResponse());
	std::string line;

	if (!HTTPRules::isDocumentResponse(activeClient.getCGIResponse()))
	{
		logger::info("CGI response is not well-formatted.");
		e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
		return (int)EReturnValues::FAILURE_FATAL;
	}
	std::unordered_map<std::string, std::string, ft::CaseInsensitiveHash, ft::CaseInsensitiveEqual> cgi_headers;
	std::string cgi_body;
	while (std::getline(cgiStream, line))
	{
		const std::size_t colon_pos = line.find(':');
		if (colon_pos == std::string::npos) break;
		std::string field_name = line.substr(0, colon_pos);
		std::string field_value = line.substr(colon_pos + 1);
		field_value = ft::trim(field_value, " \n\t\r\v\f");
		if (cgi_headers.find(field_name) != cgi_headers.end())
		{
			logger::error("CGI response contains multiple headers for ", field_name);
			return (int)EReturnValues::FAILURE_FATAL;
		}
		cgi_headers.insert({field_name, field_value});
	}
	if (line == "\r")
	{
		const std::size_t double_clrf_pos = activeClient.getCGIResponse().find("\r\n\r\n");
		if (double_clrf_pos == std::string::npos)
			cgi_body = "";
		else
			cgi_body = activeClient.getCGIResponse().substr(double_clrf_pos);
	}
	else
	{
		logger::error("Invalid CGI response");
		return (int)EReturnValues::FAILURE_FATAL;
	}
	// check out "status" header -> use to build first line of the response
	auto it = cgi_headers.find("status");
	if (it != cgi_headers.end())
		response_ = http_version_ + ' ' + cgi_headers["status"] + "\r\n";
	else
		response_ = http_version_ + ' ' + toString(EHTTPStatusCode::OK) + "\r\n";
	// every other item: just print as is
	for (auto& header : cgi_headers)
	{
		if (!ft::ciEqual(header.first, "status")) response_ += header.first + ": " + header.second + "\r\n";
	}
	// then the body
	response_ += "\r\n";
	response_ += cgi_body;
	return (int)EReturnValues::SUCCESS;
}

/**
 * Searches for the location to be redirected to, then returns a string
 * containing the location header needed to find the redirected page (the request
 * target, but replacing old location name with new location name). The function
 * also stores the correct redirection status code.
 */
std::string HTTPResponse::handleRedirect()
{
	std::string request_loc = request_target_.substr(0, ft::findnth(request_target_, '/', 1) - 1);
	std::vector<LocationConfig> location_vec = Config::serverVec_[server_idx_].getLocations();
	std::string new_loc_name;
	for (LocationConfig& location : location_vec)
	{
		if (request_loc == location.getName())
		{
			e_status_code_ = toStatusCode(location.getReturn().first);
			std::string new_loc_name = location.getReturn().second;
			return (new_loc_name + request_target_.substr(request_loc.size()));
		}
	}
	return "";
}

/** Create a response_ string from the other variables stored in the object.
 */
void HTTPResponse::buildResponse(Client& activeClient)
{
	logger::debug("Generate response with: ", toString(e_status_code_));
	std::size_t content_length_;

	if (was_cgi_)
	{
		if (activeClient.getClientStatus() == EClientStatus::FATAL)
			e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
		else if (buildCgiResponse(activeClient) == (int)EReturnValues::FAILURE_FATAL)
		{
			logger::error("Failed to build CGI response from CGI output");
			e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
		}
		else
			return;
	}
	buildResponseBody();
	content_length_ = body_.length();
	if (e_status_code_ == EHTTPStatusCode::NO_CONTENT)
	{
		response_ = http_version_ + ' ' + toString(e_status_code_) + "\r\n" + "Date: " + http::generateIMFFixdate()
				  + "\r\n\r\n";
	}
	else
	{
		response_ = http_version_ + ' ' + toString(e_status_code_) + "\r\n" + "Date: " + http::generateIMFFixdate()
				  + "\r\n" + "Content-Length: " + std::to_string(content_length_) + "\r\n";
		if (content_length_ != 0) response_ += "Content-Type: " + content_type_ + "\r\n";
		std::vector<std::string> allowed_methods_;
		switch (e_status_code_)
		{
			case EHTTPStatusCode::CREATED: response_ += "Location: " + created_post_ + "\r\n"; break;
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
				response_ += "Accept: ";
				std::size_t idx = 0;
				for (auto mime_type : http::supported_content_types)
				{
					if (idx > 0) response_ += ", ";
					response_ += mime_type;
					idx += 1;
				}
				response_ += "\r\n";
				break;
			}
			case EHTTPStatusCode::MOVED_PERMANENTLY: [[fallthrough]];
			case EHTTPStatusCode::FOUND: [[fallthrough]];
			case EHTTPStatusCode::TEMPORARY_REDIRECT: [[fallthrough]];
			case EHTTPStatusCode::PERMANENT_REDIRECT:
			{
				response_ += "Location: ";
				response_ += handleRedirect();
				response_ += "\r\n";
			}
			default: break;
		}
		if (request_method_ != EMethod::HEAD)
		{
			if (content_type_.starts_with("image")) logger::debug("\n", response_);
			response_ += "\r\n" + body_;
			if (!content_type_.starts_with("image")) logger::debug("\n", response_);
		}
	}
}

/* Getters */
std::string HTTPResponse::getResponse() const
{
	return response_;
}

/**
 * Returns content type based on error_page_file_path_ extension. Returns invalid
 * if not in map.
 */
std::string HTTPResponse::getContentType() const
{
	std::filesystem::path p(error_page_file_path_);
	std::string ext = p.extension().string();

	auto it = http::extension_to_mime_map.find(ext);
	if (it != http::extension_to_mime_map.end()) return std::string(it->second);
	return ("invalid");
}

/** Returns true if e_method is allowed in the server or location. */
bool HTTPResponse::checkIfMethodAllowed(EMethod e_method)
{
	std::string methodString = toString(e_method);
	logger::debug("Method: ", methodString);

	std::vector<std::string> allowed_methods;
	if (valid_location_)
		allowed_methods = request_location_.getMethods();
	else
		allowed_methods = Config::serverVec_[server_idx_].getMethods();

	std::vector<std::string>::iterator it = std::find(allowed_methods.begin(), allowed_methods.end(), methodString);
	return it != allowed_methods.end();
}

/**
 * Updates the request_target_ variable by removing the location name from
 * it, since we will be adding the location-specific root there instead.
 */
void HTTPResponse::updateRequestTarget(std::string locationName)
{
	request_target_.erase(0, locationName.length());
}

/**
 * Checks which method is to be executed, determine if it is allowed in this
 * server or location, and if so execute it.
 */
void HTTPResponse::executeRequest(std::string active_directory, EMethod e_method, Client& activeClient)
{
	logger::trace("Checking if a status code was already set.");
	if (http::error_status_codes.contains(e_status_code_)) return;
	if (!checkIfMethodAllowed(e_method))
	{
		e_status_code_ = EHTTPStatusCode::METHOD_NOT_ALLOWED;
		return;
	}
	logger::trace("Checking valid locations");
	if (valid_location_)
	{
		logger::debug("Valid location found to be true!");
		active_directory = request_location_.getRoot();
		updateRequestTarget(request_location_.getName());
		logger::trace("Current request location: ", request_location_.getName());
	}
	logger::trace("Checking active_directory");
	if (active_directory.compare("/")) active_directory = std::filesystem::relative(active_directory, "/");
	switch (e_method)
	{
		case EMethod::GET:
			logger::trace("ExecuteRequest found: GET");
			handleGET(active_directory, activeClient);
			break;
		case EMethod::HEAD:
			logger::trace("ExecuteRequest found: HEAD");
			handleGET(active_directory, activeClient);
			break;
		case EMethod::POST:
			logger::trace("ExecuteRequest found: POST");
			handlePOST(active_directory, activeClient);
			break;
		case EMethod::DELETE:
			logger::trace("ExecuteRequest found: DELETE");
			handleDELETE(active_directory);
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
 * Handles a directory for a GET request, by searching for the config-determined
 * index file. If not found, serve autoindex if allowed in config. If neither,
 * set status code 404.
 */
HTTPResponse::EHandleDirReturn HTTPResponse::handleDirectory(std::string active_directory)
{
	std::filesystem::path full_dir;
	if (request_target_ != "/" && active_directory != "/")
		full_dir = std::filesystem::path(active_directory + request_target_);
	else if (request_target_ != "/")
		full_dir = std::filesystem::path(request_target_);
	else
		full_dir = std::filesystem::path(active_directory);
	if (full_dir.c_str()[0] == '/')
		full_dir = std::filesystem::relative(full_dir, "/");
	logger::debug("Targeted directory: ", full_dir);
	logger::debug("Active directory: ", active_directory);
	try
	{
		if (!std::filesystem::exists(full_dir))
		{
			logger::info("Directory not found.");
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			return EHandleDirReturn::NONE_AVAILABLE;
		}
	}
	catch(const std::exception& e)
	{
		logger::info("No permissions for targeted directory.");
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		return EHandleDirReturn::NONE_AVAILABLE;
	}
	
	std::string index_file;
	if (valid_location_)
		index_file = request_location_.getIndex();
	else
		index_file = Config::serverVec_[server_idx_].getIndex();
	std::filesystem::path full_path = full_dir / index_file;
	logger::debug("Looking for File: ", full_path);
	if (full_path.c_str()[0] == '/') full_path = std::filesystem::relative(full_path, "/");
	try
	{
		if (std::filesystem::exists(full_path))
		{
			target_path_ = full_path.string();
			logger::debug("Target path: ", target_path_);
			return EHandleDirReturn::STORED_FILE;
		}
	}
	catch(const std::exception& e)
	{
		logger::debug("No permissions.");
	}

	bool auto_index_;
	if (valid_location_)
		auto_index_ = request_location_.getAutoIndex();
	else
		auto_index_ = Config::serverVec_[server_idx_].getAutoindex();
	if (auto_index_)
	{
		logger::trace("Going to generate an autoindex and set content type to text/html");
		generateAutoIndex(full_dir);
		content_type_ = "text/html";
		return EHandleDirReturn::STORED_AUTOINDEX;
	}
	e_status_code_ = EHTTPStatusCode::NOT_FOUND;
	return EHandleDirReturn::NONE_AVAILABLE;
}

/** Handle GET requests. First check for CGI, then if target is a directory, and then
 * find the file.
 */
void HTTPResponse::handleGET(std::string active_directory, Client& activeClient)
{
	logger::trace("Function handleGET trying to GET: ", request_target_);
	std::string target_extension = ft::getFileExtension(request_target_);
	logger::debug("Extension found: ", target_extension);
	if (target_extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().size()
		&& (request_location_.getCgiTypes()[target_extension] != ""))
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		storeTargetPathAndInfo();
		logger::debug("cgi path: ", cgi_path_);
		std::filesystem::path full_path;
		try
		{
			full_path = active_directory + "/" + target_path_.c_str();
			logger::debug("target path with directory: ", full_path.c_str());
			if (!std::filesystem::exists(full_path))
			{
				logger::info("Cannot find: ", target_path_);
				e_status_code_ = EHTTPStatusCode::NOT_FOUND;
				return;
			}
		}
		catch(const std::exception& e)
		{
			logger::info("No permissions", target_path_);
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			return;
		}
		if (::access(full_path.c_str(), R_OK) != 0)
		{
			logger::info("CGI script path does not have read permissions.\n");
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			return;
		}
		was_cgi_ = true;
		handleGetCgi(active_directory, activeClient);
		ft::freeArrayContent(cgi_commands_);
		return;
	}
	EHandleDirReturn returnVal = EHandleDirReturn::STORED_FILE;
	logger::debug("Request target before directory check: ", request_target_);
	logger::debug("Target path: ", target_path_);
	if (request_target_.back() == '/' || request_target_ == "")
	{
		logger::trace("Handle Directory Start");
		returnVal = handleDirectory(active_directory);
		logger::trace("Handle Directory End");
		if (returnVal == EHandleDirReturn::NONE_AVAILABLE) return;
	}
	else
	{
		target_path_ = std::filesystem::path(active_directory) += request_target_;
		logger::debug("Request target: ", request_target_);
		logger::debug("Target path: ", target_path_);
		if (ft::getContentTypeFromExtension(target_extension) == std::nullopt)
		{
			logger::debug("Target extension leads to invalid content type.");
			e_status_code_ = EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE;
			return;
		}
	}
	if (returnVal == EHandleDirReturn::STORED_AUTOINDEX) return;
	if (target_path_.c_str()[0] == '/') target_path_ = std::filesystem::relative(target_path_, "/");
	logger::debug("Opening: ", target_path_);
	try
	{	
		if (!std::filesystem::exists(target_path_))
		{
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			return;
		}
	}
	catch(const std::exception& e)
	{
		logger::info("No permissions.");
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		return;
	}

	std::ifstream infile;
	infile.open(target_path_);
	if (infile.fail())
	{
		extra_body_content_ = "Target exists but failed to open.";
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		return;
	}
	std::string line;
	while (std::getline(infile, line)) response_body_ += line += "\n";
	infile.close();
	target_extension = ft::getFileExtension(target_path_.c_str());
	content_type_ = ft::getContentTypeFromExtension(target_extension).value_or("invalid");
	logger::debug("Content type in handleGET currently stored as: ", content_type_);
}

/** Execute POST requests */
void HTTPResponse::handlePOST(std::string active_directory, Client& activeClient) noexcept
{
	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	if (target_extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().size()
		&& request_location_.getCgiTypes()[target_extension] != "")
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		logger::debug("Stored cgi path: ", cgi_path_);
		storeTargetPathAndInfo();
		std::filesystem::path full_path;
		try
		{
			full_path = active_directory + "/" + target_path_.c_str();
			logger::debug("target path with directory: ", full_path.c_str());
			if (!std::filesystem::exists(full_path))
			{
				logger::info("Cannot find: ", target_path_);
				e_status_code_ = EHTTPStatusCode::NOT_FOUND;
				return;
			}
		}
		catch(const std::exception& e)
		{
			logger::info("No permissions", target_path_);
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			return;
		}
		if (::access(full_path.c_str(), R_OK) != 0)
		{
			logger::info("CGI script path does not have read permissions.\n");
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			return;
		}
		was_cgi_ = true;
		handlePostCgi(active_directory, activeClient);
		ft::freeArrayContent(cgi_commands_);
		return;
	}
	std::string upload_path_ = Config::serverVec_[server_idx_].getUploadPath();
	if (valid_location_) upload_path_ = request_location_.getUploadPath();
	if (upload_path_.c_str()[0] == '/') upload_path_ = std::filesystem::relative(upload_path_, "/");
	logger::debug("Upload path: ", upload_path_);
	try
	{
		if (!std::filesystem::exists(upload_path_))
		{
			logger::info("UPLOAD path does not exist.\n");
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			return;
		}
	}
	catch(const std::exception& e)
	{
		logger::info("No permissions for upload path");
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		return ;
	}
	if (::access(upload_path_.c_str(), W_OK) != 0)
	{
		logger::info("UPLOAD path does not have write permissions.\n");
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		extra_body_content_ = "Upload path does not have write permissions.";
		return;
	}
	std::string_view content_type;
	if (request_field_line_map_.find("content-type") != request_field_line_map_.end())
		content_type = request_field_line_map_.at("content-type")[0];
	else
		content_type = "application/octet-stream";
	std::string_view new_file_extension = getExtensionFromType(content_type);
	if (new_file_extension == "invalid")
	{
		logger::info("Setting status to 415 because request content_type creates invalid extension.");
		e_status_code_ = EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE;
		return;
	}

	std::string file_name = ft::generateUUID();
	logger::trace("Creating a file of type ", content_type);
	file_name += new_file_extension;
	std::filesystem::path new_file_path = std::filesystem::path(upload_path_) / file_name;
	std::ofstream outfile;
	outfile.open(new_file_path);
	if (outfile.fail())
	{
		logger::error("Failed opening output file: ", file_name);
		extra_body_content_ = "ERROR: failed to open the created file (" + file_name + ") to write content into it.";
		e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
		return;
	}
	if (request_field_line_map_.contains("Transfer-Encoding"))
		outfile << http::chunkedDecoder(request_body_);
	else
		outfile << request_body_;
	created_post_ = new_file_path;
	created_post_ = "/" + created_post_;
	e_status_code_ = EHTTPStatusCode::CREATED;
}

/** Checks if the CGI target_path_ contains extra PATH_INFO. If so, stores that
 * separately and takes that away from target_path_. If not, target_path_ stays
 * the same.
 */
void HTTPResponse::storeTargetPathAndInfo()
{
	const std::size_t dot_pos = request_target_.find_last_of('.');
	std::string post_dot = std::string(request_target_.substr(dot_pos));

	// beyond the extension there could be extra PATH_INFO to be removed
	const std::size_t slash_pos = post_dot.find_first_of('/');
	if (slash_pos == std::string_view::npos)
		target_path_ = request_target_.substr(1);
	else
	{
		target_path_ = request_target_.substr(1, slash_pos + dot_pos - 1);
		path_info_ = post_dot.substr(slash_pos + 1);
	}
}

/** Executes a CGI get request. */
void HTTPResponse::handleGetCgi(std::string active_directory, Client& activeClient)
{
	// storeTargetPathAndInfo();
	int sv[2];
	if (::socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1)
	{
		logger::error("Error: pipe() failed in GET handler.\n");
		return;
	}
	generateEnv();
	logger::debug("Printing the envp created:");
	for (std::string i : envp_vec_) logger::debug("> ", i);
	pid_t pid = ::fork();

	if (pid == 0)
	{
		::close(sv[0]);
		::dup2(sv[1], STDOUT_FILENO);
		::close(sv[1]);
		if (::chdir((active_directory).c_str()) < 0)
		{
			logger::error("Chdir failed.");
			exit(1);
		}
		char* cmds[3];

		cmds[0] = ::strdup(cgi_path_.c_str());
		cmds[1] = ::strdup(target_path_.c_str());
		cmds[2] = NULL;
		if (::execve(cgi_path_.c_str(), cmds, getEnvp().data()) < 0)
		{
			logger::error("Execve fail", cmds[0], " : ", cmds[1]);
			::exit(1);
		}
	}
	else
	{
		::close(sv[1]);
		activeClient.configureCgi(sv[0], pid, std::chrono::steady_clock::now());
		activeClient.setClientStatus(EClientStatus::PROCESSING);
		return;
	}
}

/** Executes a CGI post request. */
void HTTPResponse::handlePostCgi(std::string active_directory, Client& activeClient)
{
	// storeTargetPathAndInfo();
	int sv[2];
	if (::socketpair(AF_UNIX, SOCK_STREAM, 0, sv))
	{
		logger::error("socketpair() failed.\n");
		e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
	}
	generateEnv();
	logger::debug("Printing the envp created:");
	for (std::string i : envp_vec_) logger::debug("> ", i);
	pid_t pid = fork();
	if (pid < 0)
	{
		logger::error("fork() failed.\n");
		e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
	}
	if (pid == 0)
	{
		close(sv[0]);
		dup2(sv[1], STDIN_FILENO);
		dup2(sv[1], STDOUT_FILENO);
		close(sv[1]);
		if (::chdir(active_directory.c_str()) < 0)
		{
			logger::error("Chdir failed.");
			exit(1);
		}
		char* cmds[3];
		cmds[0] = strdup(cgi_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;
		if (::execve(cmds[0], cmds, getEnvp().data()) < 0)
		{
			logger::error("Execve fail", cmds[0], " : ", cmds[1]);
			exit(1);
		}
	}
	else
	{
		close(sv[1]);
		write(sv[0], request_body_.c_str(), request_body_.length());
		shutdown(sv[0], SHUT_WR);
		activeClient.configureCgi(sv[0], pid, std::chrono::steady_clock::now());
		activeClient.setClientStatus(EClientStatus::PROCESSING);
		return;
	}
}

/* Execute delete request. Only allowed if the file extension is one of our allowed types. */
void HTTPResponse::handleDELETE(std::string active_directory) noexcept
{
	target_path_ = active_directory + request_target_;
	if (target_path_.c_str()[0] == '/') target_path_ = std::filesystem::relative(target_path_, "/");
	logger::debug("Trying to delete target path", target_path_);
	if (ft::getContentTypeFromExtension(request_target_) == std::nullopt)
	{
		logger::debug("Trying to delete item with an unknown extension.");
		e_status_code_ = EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE;
	}
	try
	{
		if (!std::filesystem::exists(target_path_))
		{
			logger::debug("DELETE target does not exist");
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			return ;
		}
	}
	catch(const std::exception& e)
	{
		logger::debug("DELETE target is missing permissions");
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		return ;
	}
	if (std::filesystem::is_directory(target_path_))
	{
		logger::debug("DELETE target is a directory");
		extra_body_content_ = "Delete target is a directory.";
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
	}
	else if (::access(target_path_.c_str(), W_OK) != 0)
	{
		logger::debug("DELETE Target does not have write permissions");
		extra_body_content_ = "Delete target does not have write permissions.";
		e_status_code_ = EHTTPStatusCode::FORBIDDEN;
	}
	else
	{
		std::filesystem::remove(target_path_);
		e_status_code_ = EHTTPStatusCode::NO_CONTENT;
	}
}

/** Generate environment variables */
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
	for (auto& env : envp_vec_) envp_.push_back(env.data());
	envp_.push_back(nullptr);
}

std::string HTTPResponse::generateEnvRequest(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REQUEST_METHOD")
		return toString(request_method_);
	else if (meta_variable == "QUERY_STRING")
		return query_string_;
	else if (meta_variable == "SCRIPT_NAME")
		return request_target_;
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
	if (meta_variable == "PATH_INFO")
		return path_info_;
	else if (meta_variable == "PATH_TRANSLATED")
	{
		return ("HTTP://" + Config::serverVec_[server_idx_].getHostname() + ":"
				+ std::to_string(Config::serverVec_[server_idx_].getListen()) + "/" + path_info_);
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
		return client_address_;
	else if (meta_variable == "REMOTE_HOST")
		return client_address_;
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

/** Returns an extension based on the content_type. Returns "invalid" if not in
 * the map.
 * Inverse of getContentType from HTTPResponse. */
std::string_view HTTPResponse::getExtensionFromType(std::string_view content_type) const
{
	auto it = http::mime_to_extension_map.find(content_type);
	if (it != http::mime_to_extension_map.end()) return it->second;

	return "invalid";
}

/** Generate a HTML page containing an index page for the folder in folder_name.
 * Stores the pages in response_body_.
 */
void HTTPResponse::generateAutoIndex(std::string folder_name)
{
	logger::debug("Generating autoindex for: ", folder_name);
	std::string pageContent = "<!DOCTYPE html>\n<html>\n<body>\n";
	pageContent += "<h1>Autoindex " + folder_name + "</h1>\n<p>\n<ul>\n";
	// open folder
	// returns a pointer to the first item in the directory with name
	DIR* dir;
	dir = opendir(folder_name.c_str());
	if (!dir)
	{
		logger::error("Failed to open folder");
		return;
	}
	// keeps reading and storing in dirstruct, then storing the name in pageContent
	while (1)
	{
		struct dirent* dirstruct = ::readdir(dir);
		if (!dirstruct) break;
		pageContent += "<li>";
		pageContent += dirstruct->d_name;
		pageContent += "</li>\n";
	}
	// free dir created by opendir()
	::closedir(dir);
	pageContent += "</ul>\n</p>\n</body>\n</html>\n";
	logger::debug("Generated autoindex:\n", pageContent);
	logger::debug("End autoindex.");
	response_body_ = pageContent;
	return;
}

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