#include "HTTPRequest.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include "colors.hpp"
#include <charconv>

#define READSIZE 100 // for grabbing output from CGI

HTTPRequest::HTTPRequest()
{

}

HTTPRequest::HTTPRequest(std::string_view request) : request_(request)
{
	std::cout << "Constructing request: '"
			  << request
			  << "'\n";
}

void HTTPRequest::executeRequest()
{
	switch (e_method_)
	{
		case EMethod::GET:
		 	std::cout << "executeRequest found: GET!\n";
			handleGET();
			break;
		case EMethod::HEAD: break;
		case EMethod::POST:
			std::cout << "executeRequest found: POST!\n";
			handlePOST();
			break;
		case EMethod::DELETE: break;
		default:
			break;
	}

}

HTTPResponse HTTPRequest::generateHTTPResponse()
{
	HTTPResponse response(*this);

	response.buildResponse();

	return response;
}

void HTTPRequest::appendMessageBody(std::string_view data, ERequestStatus status) noexcept
{
	e_request_status_ = status;

	const std::size_t header_end = data.find("\r\n\r\n");
	if (header_end == std::string_view::npos) return;
	const std::size_t message_body_start = header_end + CRLF_LEN * 2;
	message_body_ = data.substr(message_body_start);
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parse(ERequestStatus e_request_status) noexcept
{
	e_request_status_ = e_request_status;
	std::expected<bool, EHTTPStatusCode> request_ret;

	// No need to check twice if request_ is an invalid http message when we're at the message body.
	if (e_request_state_ != ERequestState::MESSAGE_BODY)
	{
		request_ret = isHTTPMessage(request_);
		if (!request_ret.has_value()) return std::unexpected(request_ret.error());
		if (!request_ret.value()) return false;
	}

	// A finite state machine.
	// This switch case functions like a checkpoint system to continue where it left off.
	// Prevents redundant checks.
	switch (e_request_state_)
	{
		case ERequestState::START_LINE:
		{
			const std::size_t request_line_len = request_.find("\r\n");
			request_line_ = std::string_view(request_.data(), request_line_len);

			request_ret = parseRequestLine();
			if (!request_ret.has_value()) return std::unexpected(request_ret.error());
			if (!request_ret.value() && e_request_status_ == ERequestStatus::TIMEOUT) return (std::unexpected(EHTTPStatusCode::BAD_REQUEST));
			if (!request_ret.value()) return false;
			e_request_state_ = ERequestState::FIELD_LINE;

			[[fallthrough]];
		}
		case ERequestState::FIELD_LINE:
		{
			const std::size_t field_line_body_seperator_pos = request_.find("\r\n\r\n");
			const std::size_t field_line_start = request_line_.length() + CRLF_LEN;
			const std::size_t field_line_len = field_line_body_seperator_pos - field_line_start + CRLF_LEN;
			field_line_ = std::string_view(request_.data() + field_line_start, field_line_len);

			request_ret = parseFieldLine();
			if (!request_ret.has_value()) return std::unexpected(request_ret.error());
			if (!request_ret.value() && e_request_status_ == ERequestStatus::TIMEOUT) return (std::unexpected(EHTTPStatusCode::BAD_REQUEST));
			if (!request_ret.value()) return false;
			e_request_state_ = ERequestState::MESSAGE_BODY;

			[[fallthrough]];
		}
		case ERequestState::MESSAGE_BODY:
		{
			request_ret = parseMessageBody();
			if (!request_ret.has_value()) return std::unexpected(request_ret.error());
			if (!request_ret.value() && e_request_status_ == ERequestStatus::TIMEOUT) return (std::unexpected(EHTTPStatusCode::BAD_REQUEST));
			if (!request_ret.value()) return false;
			e_request_state_ = ERequestState::END;

			break;
		}
		default:
			break;
	}

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseRequestLine() noexcept
{
	auto request_result = extractMethod();
	if (!request_result.has_value())
		return std::unexpected(request_result.error());

	request_result = extractRequestTarget();
	if (!request_result.has_value())
		return std::unexpected(request_result.error());

	request_result = extractHTTPVersion();
	if (!request_result.has_value())
		return std::unexpected(request_result.error());

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::extractMethod() noexcept
{
	const std::size_t space_pos = request_line_.find(' ');
	const std::string_view method_str = request_line_.substr(0, space_pos);
	auto supported_methods_it = http::supported_methods.find(method_str);
	if (supported_methods_it != http::supported_methods.end())
	{
		e_method_ = supported_methods_it->second;
	}
	else if (http::unsupported_methods.count(method_str))
	{
		return std::unexpected(EHTTPStatusCode::METHOD_NOT_ALLOWED);
	}
	else
	{
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);

	// TODO: Check length of the request target and throw an error if it's too long.
	/*
	if (request_target > URILimit_)
		return std::unexpected(EHTTPStatusCode::URI_TOO_LONG);
	*/
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::extractHTTPVersion() noexcept
{
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	if (!http::supported_http_versions.count(http_version_))
		return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseFieldLine() noexcept
{
	// TODO: Check field length
	/*
	if (field_line_.length() > fieldlineLimit_)
		return std::unexpected(EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE);
	*/

	// Reserve memory in advance.
	const std::size_t crlf_count = ft::countOccurrences(field_line_, "\r\n");
	field_line_map_.reserve(crlf_count);

	std::size_t idx = 0;
	const std::size_t len = field_line_.length();

	while (idx < len)
	{
		const std::size_t colon_pos = field_line_.find(':', idx);
		const std::size_t field_name_start = idx;
		const std::size_t field_name_len = colon_pos - field_name_start;
		const std::string_view field_name = field_line_.substr(field_name_start, field_name_len);

		// Some field-name definitions must be unique. So we error if it's already stored.
		if (http::unique_fields.count(field_name) && field_line_map_.count(field_name))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		idx = colon_pos + 1;

		const std::size_t crlf_pos = field_line_.find("\r\n", idx);
		const std::size_t field_value_start = idx;
		const std::size_t field_value_len = crlf_pos - field_value_start;
		const std::string_view field_value = field_line_.substr(field_value_start, field_value_len);

		// Value of Content-Type gets delimited by a `;` as opposed to a `,`
		// Using a case-insensitive string check as Content-Type can be in any case.
		if (ft::ciEqual(field_name, "Content-Type"))
		{
			// Value of Content-Type has special rules.
			if (!isContentType(trim(field_value, " \t"))) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
			extractFieldValueElements(field_name, field_value, ';');
		}
		else
		{
			extractFieldValueElements(field_name, field_value);
		}

		idx = crlf_pos + CRLF_LEN;
	}

	auto required_field_names_ret = validateFieldLines();
	if (!required_field_names_ret.has_value())
		return std::unexpected(required_field_names_ret.error());

	return true;
}

void HTTPRequest::extractFieldValueElements(std::string_view field_name, std::string_view field_value, unsigned char delimiter) noexcept
{
	std::size_t idx = 0;
	std::size_t field_element_start = 0;
	std::size_t field_element_len;
	bool in_quotes = false;
	while (idx < field_value.length())
	{
		const unsigned char chr = static_cast<unsigned char>(field_value[idx]);
		if (isDQUOTE(chr))
		{
			in_quotes = !in_quotes;
		}
		else if (chr == '\\' && in_quotes)
		{
			idx += 1;
		}
		else if (chr == delimiter && !in_quotes)
		{
			field_element_len = idx - field_element_start;
			const std::string_view element_raw = field_value.substr(field_element_start, field_element_len);
			const std::string_view element_trimmed = trim(element_raw, " \t");
			const std::string_view element_stripped = stripDoubleQuotes(element_trimmed);
			field_line_map_[field_name].push_back(element_stripped);
			field_element_start = idx + 1;
		}
		idx += 1;
	}
	if (field_element_start < field_value.length())
	{
		field_element_len = idx - field_element_start;
		const std::string_view element_raw = field_value.substr(field_element_start, field_element_len);
		const std::string_view element_trimmed = trim(element_raw, " \t");
		const std::string_view element_stripped = stripDoubleQuotes(element_trimmed);
		field_line_map_[field_name].push_back(element_stripped);
	}
}

std::string_view HTTPRequest::stripDoubleQuotes(std::string_view quoted_string) noexcept
{
	if (quoted_string.length() < 2) return quoted_string;

	const unsigned char front_dquote = static_cast<unsigned char>(quoted_string.front());
	const unsigned char back_dquote = static_cast<unsigned char>(quoted_string.back());
	if (isDQUOTE(front_dquote) && isDQUOTE(back_dquote))
	{
		quoted_string.remove_prefix(1);
		quoted_string.remove_suffix(1);
	}

	return quoted_string;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::validateFieldLines() noexcept
{
	for (const std::string_view field : http::required_fields)
	{
		if (!field_line_map_.contains(field))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}

	auto host_header = field_line_map_.find("Host");
	if (host_header->second.size() != 1)
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	// TODO: check if hostname is valid.
	/*
	if (host_header->second.at(0) != hostname_)
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	*/

	// Figure out what the message body is
	// Transfer-Encoding takes precedence over Content-Length if both are provided.
	auto content_length = field_line_map_.find("Content-Length");
	auto transfer_encoding = field_line_map_.find("Transfer-Encoding");
	const bool has_content_length = content_length != field_line_map_.end();
	const bool has_transfer_encoding = transfer_encoding != field_line_map_.end();
	if (has_transfer_encoding)
	{
		const auto& te_value = transfer_encoding->second;
		if (!(te_value.size() == 1 && ft::ciEqual(te_value.at(0), "chunked")))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		e_message_body_type_ = EMessageBody::CHUNKED;
	}
	else if (has_content_length)
	{
		const auto& cl_value = content_length->second;
		if (!(cl_value.size() == 1 && isContentLength(cl_value.at(0))))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		extractContentLength();
		e_message_body_type_ = EMessageBody::CONTENT_LENGTH;
	}
	else
	{
		e_message_body_type_ = EMessageBody::NONE;
	}

	// Keeping this here incase anything needs to be changed without overlooking an early return.
	if (e_message_body_type_ == EMessageBody::NONE)
		return true;

	auto content_type = field_line_map_.find("Content-Type");
	if (content_type == field_line_map_.end())
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	if (!http::supported_content_types.count(content_type->second.at(0)))
		return std::unexpected(EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE);

	return true;
}

void HTTPRequest::extractContentLength() noexcept
{
	std::string_view strv = field_line_map_.find("Content-Length")->second.at(0);
	std::from_chars(strv.data(), strv.data() + strv.size(), content_length_);
}

void HTTPRequest::generateEnv() noexcept
{
	envp_.reserve(http::meta_variable_names.size());

	while (meta_variable_it_ != http::meta_variable_names.end())
	{
		std::string_view meta_variable = *meta_variable_it_++;

		std::string str(meta_variable);
		added_meta_variables_.insert(str);
		str += "=";

		if (http::hardcoded_meta_values.count(meta_variable))
		{
			str += http::hardcoded_meta_values.find(meta_variable)->second;
		}
		else if (http::config_meta_values.count(meta_variable))
		{
			// TODO: Add a generateEnvConfig function
		}
		else if (http::request_meta_values.count(meta_variable))
		{
			str += generateEnvRequest(meta_variable);
		}
		else if (http::network_meta_values.count(meta_variable))
		{
			// TODO: Add a generateEnvNetwork function
		}
		else if (http::unsupported_meta_values.count(meta_variable))
		{
			; // Values of those meta variables will always be empty
		}

		envp_.push_back(str);
	}

	generateEnvRemaining();
}

void HTTPRequest::generateEnvRemaining() noexcept
{
	for (const auto& field_line : field_line_map_)
	{
		std::string env_str = "HTTP_";

		std::string var_name(field_line.first);
		std::transform(var_name.begin(), var_name.end(), var_name.begin(), ft::toupper);
		ft::strreplace(var_name, "-", "_");

		if (http::meta_variable_names.count(var_name))
			continue;

		env_str += var_name + "=";
		env_str += field_line.second.front();
		for (std::size_t idx = 1; idx < field_line.second.size(); idx += 1)
		{
			env_str += ",";
			env_str += field_line.second[idx];
		}

		envp_.push_back(env_str);
	}
}

std::string HTTPRequest::generateEnvRequest(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REQUEST_METHOD")
	{
		return toString(e_method_);
	}
	else if (meta_variable == "QUERY_STRING")
	{
		std::size_t questionmark_pos = request_target_.find("?");
		if (questionmark_pos == std::string_view::npos)
			return {};

		return std::string(request_target_.substr(questionmark_pos + 1));
	}
	else if (meta_variable == "SCRIPT_NAME")
	{
		std::size_t questionmark_pos = request_target_.find("?");
		if (questionmark_pos == std::string_view::npos)
			return {};

		return std::string(request_target_.substr(0, questionmark_pos));
	}
	else if (meta_variable == "CONTENT_TYPE")
	{
		if (field_line_map_.find("Content-Type") == field_line_map_.end())
			return {};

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

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseMessageBody() noexcept
{
	if (message_body_.empty())
	{
		const std::size_t message_body_start = request_.find("\r\n\r\n") + CRLF_LEN * 2;
		std::size_t message_body_len;
		if (e_message_body_type_ == EMessageBody::CONTENT_LENGTH)
		{
			message_body_len = content_length_;
		}
		else
		{
			message_body_len = request_.length() - message_body_start;
		}
		message_body_ = request_.substr(message_body_start, message_body_len);
	}

	switch (e_message_body_type_)
	{
		case EMessageBody::NONE: return parseEmptyBody();
		case EMessageBody::CONTENT_LENGTH: return parseContentLengthBody();
		case EMessageBody::CHUNKED: return parseChunkedBody();
		default: break; // HOW??
	}
	// TODO: Maybe change this
	std::cerr << "You were not meant to reach this\n";
	return std::unexpected(EHTTPStatusCode::IM_A_TEAPOT);
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseEmptyBody() noexcept
{
	// I don't think there's any case where this can return anything else.
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseContentLengthBody() noexcept
{
	std::size_t message_body_len = message_body_.length();

	// TODO: Check body limit
	/*
	if (message_body_len > bodyLimit_)
		return std::unexpected(EHTTPStatusCode::CONTENT_TOO_LARGE);
	*/

	if (message_body_len < content_length_)
	{
		return false;
	}
	if (message_body_len == content_length_)
	{
		return true;
	}
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseChunkedBody() noexcept
{
	auto message_body_ret = isChunkedBody(message_body_);
	if (!message_body_ret.has_value()) return std::unexpected(message_body_ret.error());
	if (!message_body_ret.value()) return false;

	return true;
}


void HTTPRequest::print() const
{
	std::cout	<< GREEN "---HTTP REQUEST START---\n" RESET
				<< request_ << "\n"
				<< RED "---HTTP REQUEST END---\n" RESET
				<< GREEN "---START LINE BEGIN---\n" RESET
				<< "Request Line:\t" << request_line_ << "\n"
				<< "Method:\t\t" << toString(e_method_) << "\n"
				<< "Request Target:\t" << request_target_ << "\n"
				<< "HTTP Version:\t" << http_version_ << "\n"
				<< RED "---START LINE END---\n" RESET
				<< GREEN "---FIELD LINE START---\n" RESET
				<< "Field Lines:\n" << field_line_ << "\n"
				<< BRIGHT_YELLOW << "MAPPED FIELD LINES START\n" << RESET;
				for (auto field_line : field_line_map_)
				{
					std::cout << field_line.first << ": ";
					for (auto field_value : field_line.second)
					{
						std::cout << "[" << field_value << "] ";
					}
					std::cout << "\n";
				}
	std::cout	<< RED << "MAPPED FIELD LINES END\n" << RESET
				<< RED "---FIELD LINE END---\n" RESET
				<< GREEN "---MESSAGE BODY START---\n" RESET
				<< message_body_ << "\n"
				<< RED "---MESSAGE BODY END---\n" RESET;
}


void HTTPRequest::setRequest(std::string_view request)
{
	request_ = request;
}

void HTTPRequest::setMessageBody(std::string_view message_body)
{
	message_body_ = message_body;
}

void HTTPRequest::setStatusCode(EHTTPStatusCode status_code)
{
	e_status_code_ = status_code;
}

EHTTPStatusCode HTTPRequest::getStatusCode() const
{
	return e_status_code_;
}

std::string_view HTTPRequest::getRequestLine() const
{
	return request_line_;
}

EMethod HTTPRequest::getMethod() const
{
	return e_method_;
}

std::string_view HTTPRequest::getRequestTarget() const
{
	return request_target_;
}

std::string_view HTTPRequest::getHTTPVersion() const
{
	return http_version_;
}

std::string_view HTTPRequest::getFieldLine() const
{
	return field_line_;
}

std::string		HTTPRequest::getResponseBody() const
{
	return response_body_;
}

std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash, ft::CaseInsensitiveEqual> HTTPRequest::getFieldLineMap() const
{
	return field_line_map_;
}

std::string HTTPRequest::getMessageBody() const
{
	return message_body_;
}

HTTPRequest::EMessageBody HTTPRequest::getMessageBodyType() const
{
	return e_message_body_type_;
}

std::vector<std::string> HTTPRequest::getEnvp() const
{
	return envp_;
}

#include <fstream>
// #include <cstring>
// #include <errno.h>
#include <unistd.h> // fork test
#include <stdlib.h>
#include <string.h>
#include <wait.h>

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
void HTTPRequest::handleGET()
{
	std::cout << "Inside handle GET trying to GET: " << request_target_ << "\n";

	/** TEST FOR EXECUTING A CGI(can be implemented more broadly later) */
	if (request_target_ == "/hello.py")
	{
		// presumably we have to set pipes so the output from the CGI can be grabbed again
		int fds[2];
		if (pipe(fds) == -1)
		{
			std::cerr << "Error: pipe() failed in GET handler.\n";
			// return error
			return ;
		}

		// also we need to pass env somehow
		pid_t pid = fork();

		if (pid == 0)
		{
			std::cout << BRIGHT_PURPLE "\n\nIn handleGET child process!\n\n" RESET;

			// set pipes
			dup2(fds[0], STDIN_FILENO);
			dup2(fds[1], STDOUT_FILENO);

			// find another way to make the inputs so we don't malloc stuff
			char *cmds[3];
			cmds[0] = strdup("/bin/python");
			cmds[1] = strdup("cgi-bin/hello.py");
			cmds[2] = NULL;
			execve(cmds[0], cmds, env_); // env currently is just a copy of envp

		}
		else
		{
			wait(NULL);
			// print what was put in stdout by the child process
			std::string childContent;
			if (readFromPipe(fds[0], childContent) < 0)
			{
				std::cerr << "handleGET read fail!\n";
				return ; // error code!
			}
			std::cout << "CHILD CONTENT: '" << childContent << "'\n";
			// child content should be stored in response -> can contain headers & a body

			/**
			from subj "If no content_length is returned from the CGI,
			EOF will mark the end of the returned data."

			i think we should probably read the entire thing since we don't know
			when body starts? and then figure it out on parsing
			*/

			return;
		}
	}
	/** CGI TEST DONE, REAL CODE BELOW */

	std::cout << "trying to open: " << request_target_ << "\n";
	// strip / or replace / with root directory!
	// temp hardcoding while we figure out what to do with /
	// if (request_target_.compare("/favicon.ico") == 0)
	// {
	// 	std::cout << "opening favicon\n";
		std::ifstream infile("favicon.ico", std::ios::in | std::ios::binary);
	// }
	// else
	// 	std::ifstream infile((std::string)request_target_, std::ios::in | std::ios::binary);

	/** check if target is a folder -> if so:
	 * 1) if there's a file called index.html or index.htm, grab that content
	 * 1b) should those be the names? or should the name be whatever is
	 * 		stored in index_ for that location/server?
	 * 2) check if autoindex is on, if yes run generateAutoIndex(foldername);
	 * 		if not, 403 makes sense, or we can be secretive and do 404
	*/

	/**
	 * check if target is CGI?
	 * if so: check type (by using extension?) to determine what program to put in execve
	 * then use forking part above
	 * store ENV string array according to CGI RFC -> function to save each request header?
	 */

	if (!infile)
	{
		std::cerr << "ERROR (remove message): GET request file not opened\n";
		if (errno == EACCES)
			e_status_code_ = EHTTPStatusCode::FORBIDDEN;
			// do we need to add a body text/html for this?
		else
			e_status_code_ = EHTTPStatusCode::NOT_FOUND;
			// do we need to add a body text/html for this?
		return ;
	}

	// do something with the file content? just storing it as the response body now
	// if the type is an image we need to do something different bc it looks Bad
	std::string line;
	while (std::getline(infile, line))
		response_body_ += line += "\n";

	// check success of creating body? in case we need to change the status code from SUCCESS

	infile.close();
}

/** Reads all input from pipe and stores in a string. Could be a general function? */
int HTTPRequest::readFromPipe(int fd, std::string &content)
{
	char readContent[READSIZE];
	int readAmount = 0;
	// keep reading until no longer reaching readsize
	int readReturn = READSIZE;
	while (readReturn == READSIZE)
	{
		readReturn = read(fd, readContent, READSIZE);
		if (readReturn < 0)
			return -1;
		content += readContent;
		readAmount++;
	}
	// cut off the final read if incomplete
	int actualSize = readAmount * READSIZE - (READSIZE - readReturn);
	content = content.substr(0, actualSize);
	return 0;
}

/** Execute POST requests - currently specifically for CGI tests, but should
 * include checks to see if we need CGI at all.
 */
void HTTPRequest::handlePOST() noexcept
{
	std::cout << "Body from request to be passed: '" << message_body_ << "'\n";

	/** TEST FOR EXECUTING A CGI(can be implemented more broadly later) */
	if (request_target_ == "/goodbye.py")
	{
		int input_pipe[2];
		int output_pipe[2];
		if (pipe(input_pipe) == -1)
		{
			std::cerr << "Error: pipe() failed in GET handler.\n";
			return ; // return error
		}
		if (pipe(output_pipe) == -1)
		{
			std::cerr << "Error: pipe() failed in GET handler.\n";
			return ; // return error
		}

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
			cmds[0] = strdup("/bin/python");
			cmds[1] = strdup("cgi-bin/goodbye.py");
			cmds[2] = NULL;

			execve(cmds[0], cmds, env_); // env currently is just a copy of envp

		}
		else
		{
			close(input_pipe[0]);
			// std::cout << "test: '" << getMessageBody().c_str() << "'\n";
			write(input_pipe[1], getMessageBody().c_str(), getMessageBody().length());
			// write(input_pipe[1], "hello", 5);
			close(input_pipe[1]);

			wait(NULL);

			std::string childContent;
			if (readFromPipe(output_pipe[0], childContent) < 0)
			{
				std::cerr << "handlePOST read() fail!\n";
				return ; // error code!
			}
			std::cout << "childContent = '" << childContent << "' END OF CHILD\n";
			// child content should be stored in response -> can contain headers & a body

			return;
		}
	}
	std::cout << "handlePOST currently being used to test goodbye.py, edit code to test others\n";
}

