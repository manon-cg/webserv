#include "HTTPExecute.hpp"
#include "HTTPParser.hpp"
#include "HTTPResponse.hpp"
#include "Client.hpp"
#include "colors.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <charconv>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <wait.h>

HTTPExecute::HTTPExecute(const HTTPParser& parser, const Client& client) :
	e_method_(parser.getMethod()),
	field_line_(parser.getFieldLine()),
	request_target_(parser.getRequestTarget()),
	message_body_(parser.getMessageBody()),
	e_status_code_(parser.getStatusCode()),
	field_line_map_(parser.getFieldLineMap()),
	content_length_(parser.getContentLength()),
	valid_location_(parser.getValidLocation()),
	request_location_(parser.getLocation()),
	index_(parser.getIndex()),
	upload_path_(parser.getUploadPath()),
	auto_index_(parser.getAutoIndex()),
	client_address_(client.getClientAddress())
{
	if (parser.getValidLocation())
	{
		allowed_methods_ = request_location_.getMethods();
	}
	else
	{
		allowed_methods_ = parser.getAllowedMethods();
	}
}

/** Returns true if e_method is allowed in the server or location. */
bool HTTPExecute::checkIfMethodAllowed(EMethod e_method)
{
	// turn e_method into string
	std::string methodString = toString(e_method);

	std::cout << "Method being checked: " << methodString << " with nbr " << (int)e_method << "\n";

	// try to find method in allowed_methods_ vector
	auto it = std::find(allowed_methods_.begin(), allowed_methods_.end(), methodString);
	return it != allowed_methods_.end();
}

/** Updates the request_target_ variable by removing the location name from
 * it, since we will be adding the location-specific root there instead.
 */
void HTTPExecute::updateRequestTarget(std::string locationName)
{
	request_target_.erase(0, locationName.length());
}

/** Checks which method is to be executed, determine if it is allowed in this
 * server or location, and if so execute it. */
void HTTPExecute::executeRequest(std::string activeDirectory, EMethod e_method)
{
	// TODO: add a check to see if the parser already set a status code!
	// if so: probably don't need to try execution
	if (http::error_status_codes.contains(e_status_code_)) return;
	if (!checkIfMethodAllowed(e_method))
	{
		e_status_code_ = EHTTPStatusCode::METHOD_NOT_ALLOWED;
		return;
	}
	if (valid_location_)
	{
		activeDirectory = request_location_.getRoot();
		std::cout << "replaced active dir with: " << activeDirectory << "\n";
		updateRequestTarget(request_location_.getName());
		std::cout << "request target is now: '" << request_target_ << "'\n";
	}
	if (activeDirectory.compare("/"))
		activeDirectory = std::filesystem::relative(activeDirectory, "/");
	switch (e_method)
	{
		case EMethod::GET:
			std::cout << "executeRequest found: GET!\n";
			handleGET(activeDirectory);
			break;
		case EMethod::HEAD: break;
		case EMethod::POST:
			std::cout << "executeRequest found: POST!\n";
			handlePOST(activeDirectory);
			break;
		case EMethod::DELETE:
			std::cout << "executeRequest found: DELETE!\n";
			handleDELETE(activeDirectory);
			break;
		default: break;
	}
}

std::string HTTPExecute::getResponseBody() const
{
	return response_body_;
}

std::filesystem::path HTTPExecute::getTargetPath() const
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
HTTPExecute::EHandleDirReturn HTTPExecute::handleDirectory(std::string activeDirectory)
{
	std::cout << "In handledirectory\n";
	std::filesystem::path fullDir;
	if (request_target_ != "/")
	{
		fullDir = std::filesystem::path(activeDirectory) / std::filesystem::path(request_target_);
	}
	else
		fullDir = std::filesystem::path(activeDirectory);
	std::cout << "full dir we're going for: " << fullDir << "\n";
	std::cout << "active dir: " << activeDirectory << "\n";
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
			index_file = index_;
		std::filesystem::path fullPath = fullDir / index_file;
		std::cout << "now looking for the file: " << index_file << "\n";
		if (std::filesystem::exists(fullPath))
		{
			target_path_ = fullPath.string();
			std::cout << "target_path is now: " << target_path_ << "\n";
			return EHandleDirReturn::STORED_FILE;
		}

		// if that file doesn't exist, see if autoindex is on
		if (valid_location_)
			auto_index_ = request_location_.getAutoIndex();
		std::cout << "autoindex: " << auto_index_ << "\n";
		if (auto_index_)
		{
			std::cout << "going to gen autoindex\n";
			generateAutoIndex(fullDir); // return val for possible errors?
			// TODO: set contenttype to text/html
			return EHandleDirReturn::STORED_AUTOINDEX;
		}

		// if neither of those, see if the standard names exist? or skip this part?
		std::array<std::string, 3> index_files = { "index.html", "index.htm", "index.txt" };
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
		return EHandleDirReturn::NONE_AVAILABLE;
	}
}

void HTTPExecute::handleGET(std::string activeDirectory)
{
	std::cout << "Inside handle GET trying to GET: " << request_target_ << "\n";

	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	std::cout << "EXTENSION FOUND: " << target_extension << "\n";
	if (target_extension.length() > 0 && valid_location_ &&
			request_location_.getCgiTypes().size() &&
			request_location_.getCgiTypes().find(target_extension) != request_location_.getCgiTypes().end())
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		std::cout << "stored cgi path: " << cgi_path_ << "\n";
		handleGetCgi(activeDirectory);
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
		target_path_ = activeDirectory + request_target_;
	}
	if (returnVal == EHandleDirReturn::STORED_AUTOINDEX)
	{
		return; // with a code to demonstrate we have a response body now
	}

	std::cout << "trying to open: " << target_path_ << "\n";

	if (!std::filesystem::exists(target_path_))
	{
		std::cerr << "ERROR (remove message): GET request file not opened\n";
		e_status_code_ = EHTTPStatusCode::NOT_FOUND;
		return;
	}
	// do something with the file content? just storing it as the response body now
	// if the type is an image we need to do something different bc it looks Bad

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
}

/** Execute POST requests - currently specifically for CGI tests, but should
 * include checks to see if we need CGI at all.
 */
void HTTPExecute::handlePOST(std::string activeDirectory) noexcept
{
	std::cout << "Body from request to be passed: '" << message_body_ << "'\n";
	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	if (target_extension.length() > 0 && valid_location_ &&
			request_location_.getCgiTypes().size() &&
			request_location_.getCgiTypes().find(target_extension) != request_location_.getCgiTypes().end())
	{
		cgi_path_ = request_location_.getCgiTypes()[target_extension];
		std::cout << "stored cgi path: " << cgi_path_ << "\n";
		handlePostCgi(activeDirectory);
		return;
	}
	std::cout << "handlePOST non-cgi time (not doing anything yet)\n";

	// overwrite upload_path with the one from location if relevant
	if (valid_location_) upload_path_ = request_location_.getUploadPath();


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
	std::string_view content_type = (field_line_map_["content-type"])[0];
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
		std::cerr << "File name you're trying to create already exists!\n";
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
	// std::cout << "going to write into file!!!: " << message_body_ << "\n";
	outfile << message_body_;
	// TODO: any other relevant info from headers that should be put in the file?
	created_post_ = new_file_path; /* if possible, prefix with 'localhost:8080/' equivalent
	* could get it from parser (hostname + port), or directly from server (client?)
	* if the new structure allows it.
	*/
	e_status_code_ = EHTTPStatusCode::CREATED;
}

void HTTPExecute::handleDELETE(std::string activeDirectory) noexcept
{
	std::cout << "Body from request to be passed: '" << message_body_ << "'\n";
	// determine if this is CGI
	std::string target_extension = ft::getFileExtension(request_target_);
	if (target_extension.length() > 0 && valid_location_ &&
			request_location_.getCgiTypes().size() &&
			request_location_.getCgiTypes().find(target_extension) != request_location_.getCgiTypes().end())
	{
		std::cout << "CGI Delete\n";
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

/** Executes a CGI get request. */
void HTTPExecute::handleGetCgi(std::string activeDirectory)
{
	std::cout << "active dir: " << activeDirectory << "\n";

	target_path_ = std::filesystem::relative(request_target_, "/");
	std::cout << "target path: " << target_path_ << "\n";

	// TODO: implement epoll with these pipes
	int fds[2];
	if (pipe(fds) == -1)
	{
		std::cerr << "Error: pipe() failed in GET handler.\n";
		// return error
		// store status code? or do that outside?
		return;
	}

	generateEnv();
	// CGI cgi(*this);
	// cgi.generateEnv();
	// auto ret = cgi.getEnvpVec();

	// std::cout << "trying to get target path '" << target_path_ << "' from cgi path '"
	// 			<< cgi_path_ << "'\n";

	pid_t pid = ::fork();

	if (pid == 0)
	{
		std::cout << BRIGHT_PURPLE "\n\nIn handleGET child process!\n\n" RESET;

		// chdir into the active directory so CGI is run in the correct directory
		printCwd();
		if (::chdir(activeDirectory.c_str()) < 0)
		{
			std::cerr << "Debug: chdir failed.\n";
			// set status code outside?
			exit(1);
		}
		printCwd();

		// set pipes
		::dup2(fds[0], STDIN_FILENO);
		::dup2(fds[1], STDOUT_FILENO);

		// find another way to make the inputs so we don't malloc stuff
		char* cmds[3];

		cmds[0] = strdup(cgi_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;
		if (::execve(cgi_path_.c_str(), cmds, getEnvp().data()) < 0)
		{
			// TODO: if python tries to run a file that doesn't exist it stalls the whole thing
			//  will probably be solved by cgi timeout?
			std::cerr << "DEBUG: execve fail\n";
			::exit(1); // find a way to store the error code in parent
		}
	}
	else
	{
		::wait(NULL);
		// print what was put in stdout by the child process
		std::string childContent;
		if (HTTPExecute::readFromPipe(fds[0], childContent) < 0)
		{
			std::cerr << "handleGET read fail!\n";
			return; // error code!
		}
		std::cout << "CHILD CONTENT: '" << childContent << "'\n";
		// store response
		// cgi.setCgiResponse(childContent);
		cgi_response_ = childContent;

		/**
		from subj "If no content_length is returned from the CGI,
		EOF will mark the end of the returned data."

		i think we should probably read the entire thing since we don't know
		when body starts? and then figure it out on parsing
		*/

		return;
	}
}

/** Executes a CGI post request. */
void HTTPExecute::handlePostCgi(std::string activeDirectory)
{
	// Since we're changing directory inside child process, the path to
	// execute can just be the request_target_ minus /.
	std::cout << "active dir: " << activeDirectory << "\n";
	// target_path_ = activeDirectory.substr(1) + request_target_;

	target_path_ = std::filesystem::relative(request_target_, "/");
	std::cout << "target path: " << target_path_ << "\n";

	int input_pipe[2];
	int output_pipe[2];
	if (pipe(input_pipe) == -1)
	{
		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
		return; // return error
	}
	if (pipe(output_pipe) == -1)
	{
		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
		return; // return error
	}

	generateEnv();
	// CGI cgi((*this));
	// cgi.generateEnv();
	// auto ret = cgi.getEnvpVec();
	// for (auto i : ret)
	// {
	// 	std::cout << i << "\n";
	// }

	// also we need to pass env somehow
	pid_t pid = fork();

	if (pid == 0)
	{
		// std::cout << BRIGHT_PURPLE "\n\nIn handlePOST child process!\n\n" << RESET;
		std::cout << "\n\nIn handlePOST child process!\n\n";

		printCwd();
		if (::chdir((activeDirectory).c_str()) < 0)
		{
			std::cerr << "Debug: chdir failed.\n";
			// set status code outside?
			exit(1);
		}
		printCwd();

		// set pipes
		dup2(input_pipe[0], STDIN_FILENO);
		close(input_pipe[1]);
		// dup2(output_pipe[0], STDIN_FILENO);
		dup2(output_pipe[1], STDOUT_FILENO);
		close(output_pipe[0]);

		// find another way to make the inputs so we don't malloc stuff
		std::cerr << "target_path_: " << target_path_ << "\n";
		std::cerr << "cgi_path: " << cgi_path_ << "\n";
		char* cmds[3];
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
		::close(input_pipe[0]);
		// std::cout << "test: '" << getMessageBody().c_str() << "'\n";
		::write(input_pipe[1], message_body_.c_str(), message_body_.length());
		// write(input_pipe[1], "hello", 5);
		::close(input_pipe[1]);

		::wait(NULL);

		std::string childContent;
		if (HTTPExecute::readFromPipe(output_pipe[0], childContent) < 0)
		{
			std::cerr << "handlePOST read() fail!\n";
			return; // error code!
		}
		std::cout << "childContent = '" << childContent << "' END OF CHILD\n";
		// child content should be stored in response -> can contain headers & a body
		// cgi.setCgiResponse(childContent);
		/** for response builder, it seems more practical to store cgi response in execute
		object instead of cgi object */
		response_body_ = childContent;

		return;
	}
}

void HTTPExecute::generateEnv() noexcept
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

std::string HTTPExecute::generateEnvRequest(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REQUEST_METHOD")
	{
		return toString(e_method_);
	}
	else if (meta_variable == "QUERY_STRING")
	{
		std::size_t questionmark_pos = request_target_.find('?');
		if (questionmark_pos == std::string_view::npos) return {};

		return std::string(request_target_.substr(questionmark_pos + 1));
	}
	else if (meta_variable == "SCRIPT_NAME")
	{
		std::size_t questionmark_pos = request_target_.find('?');
		if (questionmark_pos == std::string_view::npos) return {};

		return std::string(request_target_.substr(0, questionmark_pos));
	}
	else if (meta_variable == "CONTENT_TYPE")
	{
		if (field_line_map_.find("Content-Type") == field_line_map_.end()) return {};

		return std::string(http::findHeaderValue(field_line_, "Content-Type"));
	}
	else if (meta_variable == "CONTENT_LENGTH")
	{
		char buf[20];
		auto [ptr, error_code] = std::to_chars(buf, buf + sizeof(buf), content_length_);
		return std::string(buf, ptr);
	}

	return {};
}

std::string HTTPExecute::generateEnvConfig(std::string_view meta_variable) noexcept
{
	// inline const std::unordered_set config_meta_values =
	// {
	// 	"PATH_INFO"sv,
	// 	"PATH_TRANSLATED"sv,
	// 	"SERVER_NAME"sv,
	// 	"SERVER_PORT"sv,
	// };
	if (meta_variable == "PATH_INFO")
	{
	}
	else if (meta_variable == "PATH_TRANSLATED")
	{
	}
	else if (meta_variable == "SERVER_NAME")
	{
	}
	else if (meta_variable == "SERVER_PORT")
	{
	}

	return {};
}

std::string HTTPExecute::generateEnvNetwork(std::string_view meta_variable) noexcept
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

void HTTPExecute::generateEnvRemaining() noexcept
{
	for (const auto& field_line : field_line_map_)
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
int HTTPExecute::readFromPipe(int fd, std::string& content)
{
	char readContent[READSIZE];
	int readAmount = 0;
	// keep reading until no longer reaching readsize
	int readReturn = READSIZE;
	while (readReturn == READSIZE)
	{
		readReturn = read(fd, readContent, READSIZE);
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
std::string_view HTTPExecute::getExtensionFromType(std::string_view content_type) const
{
	auto it = http::mime_to_extension_map.find(content_type);
	if (it != http::mime_to_extension_map.end()) return it->second;

	return ".txt";
}

/** Generate a HTML page containing an index page for the folder in folderName.
 * Stores the pages in response_body_.
 */
void HTTPExecute::generateAutoIndex(std::string folderName)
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

// /** Store string as cgi_response_ variable. */
// void	HTTPExecute::setCgiResponse(std::string str)
// {
// 	str = cgi_response_;
// }

EMethod HTTPExecute::getMethod() const
{
	return e_method_;
}

std::string HTTPExecute::getFieldLine() const
{
	return field_line_;
}

std::string HTTPExecute::getRequestTarget() const
{
	return request_target_;
}

EHTTPStatusCode HTTPExecute::getStatusCode() const
{
	return e_status_code_;
}

std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash, ft::CaseInsensitiveEqual>
	HTTPExecute::getFieldLineMap() const
{
	return field_line_map_;
}

std::size_t HTTPExecute::getContentLength() const
{
	return content_length_;
}

std::string HTTPExecute::getMessageBody() const
{
	return message_body_;
}

std::vector<std::string> HTTPExecute::getAllowedMethods() const
{
	return allowed_methods_;
}

std::string HTTPExecute::getCgiResponse() const
{
	return cgi_response_;
}

std::vector<std::string> HTTPExecute::getEnvpVec() const
{
	return envp_vec_;
}

std::vector<char*> HTTPExecute::getEnvp() const
{
	return envp_;
}

std::string HTTPExecute::getCreatedPost() const
{
	return created_post_;
}