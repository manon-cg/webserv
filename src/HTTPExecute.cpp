#include "HTTPParser.hpp"
#include "HTTPExecute.hpp"
#include "HTTPResponse.hpp"
#include "CGI.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include "colors.hpp"
#include <fstream>
// #include <cstring>
// #include <errno.h>
#include <unistd.h> // fork test
#include <stdlib.h>
#include <string.h>
#include <wait.h>

HTTPExecute::HTTPExecute(const HTTPParser& parser) :
	e_method_(parser.getMethod()),
	field_line_(parser.getFieldLine()),
	request_target_(parser.getRequestTarget()),
	e_status_code_(parser.getStatusCode()),
	field_line_map_(parser.getFieldLineMap()),
	content_length_(parser.getContentLength()),
	valid_location_(parser.getValidLocation()),
	request_location_(parser.getLocation()),
	index_(parser.getIndex())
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
	if (std::find(allowed_methods_.begin(), allowed_methods_.end(),
				methodString) == allowed_methods_.end())
		return false;
	return true;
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
	if (http::error_status_codes.count(e_status_code_))
		return;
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
		case EMethod::DELETE: break;
		default:
			break;
	}

}

HTTPResponse HTTPExecute::generateHTTPResponse()
{
	HTTPResponse response(*this);

	response.buildResponse();

	return response;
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

// static void	handleFile()

/** TODO: split between handledirget and handledirpost? */
void	HTTPExecute::handleDirectory(std::string activeDirectory)
{
	std::cout << "In handledirectory\n";

	/** Testing: echo -e "GET /new-page/ HTTP/1.1\r\n\r\n" | nc localhost 8080 */
	/** with config file middlelocation */

	std::filesystem::path fullDir;
	if (request_target_ != "/")
	{
		fullDir = std::filesystem::path(activeDirectory) / std::filesystem::path(request_target_);
	}
	else
		fullDir = std::filesystem::path(activeDirectory);

	// take the / off the start of the path so exists will properly find it
	fullDir = std::filesystem::relative(fullDir, "/");

	std::cout << "full dir we're going for: " << fullDir << "\n";
	std::cout << "active dir: " << activeDirectory << "\n";

	if (!std::filesystem::exists(fullDir))
	{
		std::cout << "directory not found!\n";
		// target_path_ = "www/defaulterror.html";
		e_status_code_ = EHTTPStatusCode::NOT_FOUND;
		// store other stuff we need for response? or will this be enough for the response builder?
		return ;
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
			return ;
		}

		// if that file doesn't exist, see if autoindex is on
		// we have a generateAutoIndex(foldername) function


		// if neither of those, see if the standard names exist? or skip this part?
		std::array<std::string, 3> index_files = {"index.html", "index.htm", "index.txt"};
		for (const auto& index : index_files)
		{
			fullPath = fullDir / index;
			if (std::filesystem::exists(fullPath))
			{
				target_path_ = fullPath.string();
				return ;
			}
		}

		// if none of those, 404?
		
	}
}

void HTTPExecute::handleGET(std::string activeDirectory)
{
	std::cout << "Inside handle GET trying to GET: " << request_target_ << "\n";

	// determine if this is CGI
	std::string extension = ft::getFileExtension(request_target_);
	std::cout << "EXTENSION FOUND: " << extension << "\n";
	if (extension.length() > 0 && valid_location_ && request_location_.getCgiTypes().find(extension) != request_location_.getCgiTypes().end())
	{
		cgi_path_ = request_location_.getCgiTypes()[extension];
		std::cout << "stored cgi path: " << cgi_path_ << "\n";
		handleGetCgi(activeDirectory);
		return ;
	}
	else // split this up into multiple functions as well (handleDirectory etc)
	{
		if (request_target_.back() == '/') // requested resource is a directory
		{
			handleDirectory(activeDirectory);
		}
		else
			//handleFile(request_target_);
			// TODO: this is server root, not involving location root
			target_path_ = activeDirectory + request_target_; // replace this with the index file if present, tis just a placeholder for now
		std::cout << "trying to open: " << target_path_ << "\n";

		// temp hardcoding while we figure out what to do with /
		// if (request_target_.compare("/favicon.ico") == 0)
		// {
		// 	std::cout << "opening favicon\n";
		// 	infile.open("favicon.ico", std::ios::in | std::ios::binary);
		// }
		// else
		// 	infile.open((std::string)target_path_, std::ios::in | std::ios::binary);

		if (!std::filesystem::exists(target_path_))
		{
			std::cerr << "ERROR (remove message): GET request file not opened\n";
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			return ;
		}
		// do something with the file content? just storing it as the response body now
		// if the type is an image we need to do something different bc it looks Bad
		
		std::ifstream infile;
		infile.open(target_path_);
		// check fail -> could be not allowed
		// e_status_code_ = EHTTPStatusCode::FORBIDDEN;
		std::string line;
		while (std::getline(infile, line))
			response_body_ += line += "\n";

		// check success of creating body? in case we need to change the status code from SUCCESS
		infile.close();
	}

}

/** Execute POST requests - currently specifically for CGI tests, but should
 * include checks to see if we need CGI at all.
 */
void HTTPExecute::handlePOST(std::string activeDirectory) noexcept
{
	std::cout << "Body from request to be passed: '" << message_body_ << "'\n";
	// determine if this is CGI
	std::string extension = ft::getFileExtension(request_target_);
	if (request_location_.getCgiTypes().find(extension) != request_location_.getCgiTypes().end())
	{
		handlePostCgi(activeDirectory);
	}
	std::cout << "handlePOST currently being used to test CGIs only\n";
}

/** Executes a CGI get request. */
void HTTPExecute::handleGetCgi(std::string activeDirectory)
{
	// by definition CGI will only happen when there's an active directory
	// so replace the location name in the request_target_ with activedirectory

	std::cout << "active dir: " << activeDirectory << "\n";

	int position = request_location_.getName().length();
	target_path_ = activeDirectory.substr(1) + request_target_.substr(position);

	// presumably we have to set pipes so the output from the CGI can be grabbed again
	int fds[2];
	if (pipe(fds) == -1)
	{
		std::cerr << "Error: pipe() failed in GET handler.\n";
		// return error
		return ;
	}

	CGI cgi(*this);
	cgi.generateEnv();
	auto ret = cgi.getEnvpVec();
	// for (auto i : ret)
	// {
	// 	std::cout << i << std::endl;
	// }

	// std::cout << "trying to get target path '" << target_path_ << "' from cgi path '"
	// 			<< cgi_path_ << "'\n";

	pid_t pid = fork();

	if (pid == 0)
	{
		std::cout << BRIGHT_PURPLE "\n\nIn handleGET child process!\n\n" RESET;

		// set pipes
		dup2(fds[0], STDIN_FILENO);
		dup2(fds[1], STDOUT_FILENO);

		// find another way to make the inputs so we don't malloc stuff
		char *cmds[3];

		cmds[0] = strdup(cgi_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;
		execve(cgi_path_.c_str(), cmds, cgi.getEnvp().data());

	}
	else
	{
		wait(NULL);
		// print what was put in stdout by the child process
		std::string childContent;
		if (CGI::readFromPipe(fds[0], childContent) < 0)
		{
			std::cerr << "handleGET read fail!\n";
			return ; // error code!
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
	int position = request_location_.getName().length();
	target_path_ = activeDirectory.substr(1) + request_target_.substr(position);

	int input_pipe[2];
	int output_pipe[2];
	if (pipe(input_pipe) == -1)
	{
		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
		return ; // return error
	}
	if (pipe(output_pipe) == -1)
	{
		std::cerr << "Error: pipe() failed in CGI POST handler.\n";
		return ; // return error
	}

	CGI cgi((*this));
	cgi.generateEnv();
	auto ret = cgi.getEnvpVec();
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

		// set pipes
		dup2(input_pipe[0], STDIN_FILENO);
		close(input_pipe[1]);
		// dup2(output_pipe[0], STDIN_FILENO);
		dup2(output_pipe[1], STDOUT_FILENO);
		close(output_pipe[0]);

		// find another way to make the inputs so we don't malloc stuff
		char *cmds[3];
		cmds[0] = strdup(cgi_path_.c_str());
		cmds[1] = strdup(target_path_.c_str());
		cmds[2] = NULL;

		execve(cmds[0], cmds, cgi.getEnvp().data()); // env currently is just a copy of envp

	}
	else
	{
		close(input_pipe[0]);
		// std::cout << "test: '" << getMessageBody().c_str() << "'\n";
		write(input_pipe[1], message_body_.c_str(), message_body_.length());
		// write(input_pipe[1], "hello", 5);
		close(input_pipe[1]);

		wait(NULL);

		std::string childContent;
		if (CGI::readFromPipe(output_pipe[0], childContent) < 0)
		{
			std::cerr << "handlePOST read() fail!\n";
			return ; // error code!
		}
		std::cout << "childContent = '" << childContent << "' END OF CHILD\n";
		// child content should be stored in response -> can contain headers & a body
		// cgi.setCgiResponse(childContent);
		/** for response builder, it seems more practical to store cgi response in execute
		object instead of cgi object */

		return;
	}

}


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

std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash, ft::CaseInsensitiveEqual> HTTPExecute::getFieldLineMap() const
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

std::string	HTTPExecute::getCgiResponse() const
{
	return cgi_response_;
}
