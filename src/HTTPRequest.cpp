#include "HTTPRequest.hpp"
#include "ft.hpp"
#include "colors.hpp"
#include <algorithm>
#include <array>
#include <charconv>

HTTPRequest::HTTPRequest()
{
	
}

HTTPRequest::HTTPRequest(std::string_view request) : request_(request)
{

}

void HTTPRequest::executeRequest()
{
	// Does whatever executeRequest is supposed to do.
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
	if (e_request_state_ != ERequestState::MESSAGE_BODY)
	{
		request_ret = isHTTPMessage(request_);
		if (!request_ret.has_value()) return std::unexpected(request_ret.error());
		if (!request_ret.value()) return false;
	}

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
	static const std::unordered_map<std::string_view, EMethod> method_map =
	{
		{"GET", EMethod::GET},
		{"HEAD", EMethod::HEAD},
		{"POST", EMethod::POST},
		{"DELETE", EMethod::DELETE},
	};
	const std::size_t space_pos = request_line_.find(' ');
	const std::string_view method_str = request_line_.substr(0, space_pos);
	auto method_map_it = method_map.find(method_str);
	if (method_map_it != method_map.end())
	{
		e_method_ = method_map_it->second;
	}
	else
	{
		return std::unexpected(EHTTPStatusCode::METHOD_NOT_ALLOWED);
	}

	return true;
}

/**
 * Currently never returns a status code since I don't know how I should check for the target.
 * Probably should be handled by the execution.
 * TODO: Check length of the request target and throw an error if it's too long.
 */
std::expected<bool, EHTTPStatusCode> HTTPRequest::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::extractHTTPVersion() noexcept
{
	using namespace std::string_view_literals;

	const std::array http_versions =
	{
		"HTTP/1.1"sv,
	};
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	for (std::string_view http_version : http_versions)
	{
		if (http_version == http_version_)
			return true;
	}

	return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseFieldLine() noexcept
{
	const std::size_t crlf_count = ft::countOccurrences(field_line_, "\r\n");
	field_line_map_.reserve(crlf_count);

	static std::size_t idx = 0;
	const std::size_t len = field_line_.length();

	while (idx < len)
	{
		const std::size_t colon_pos = field_line_.find(':', idx);
		const std::size_t field_name_start = idx;
		const std::size_t field_name_len = colon_pos - field_name_start;
		const std::string_view field_name = field_line_.substr(field_name_start, field_name_len);

		idx = colon_pos + 1;

		const std::size_t crlf_pos = field_line_.find("\r\n", idx);
		const std::size_t field_value_start = idx;
		const std::size_t field_value_len = crlf_pos - field_value_start;
		const std::string_view field_value = field_line_.substr(field_value_start, field_value_len);

		extractFieldValueElements(field_name, field_value);

		idx = crlf_pos + CRLF_LEN;
	}

	auto required_field_names_ret = hasRequiredFieldNames();
	if (!required_field_names_ret.has_value())
	{
		return std::unexpected(required_field_names_ret.error());
	}

	return true;
}

void HTTPRequest::extractFieldValueElements(std::string_view field_name, std::string_view field_value) noexcept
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
		else if (chr == ',' && !in_quotes)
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

std::expected<bool, EHTTPStatusCode> HTTPRequest::hasRequiredFieldNames() noexcept
{
	using namespace std::string_view_literals;

	constexpr std::array required_fields =
	{
		"Host"sv,
		"Content-Type"sv,
		"User-Agent"sv,
	};

	for (const std::string_view field : required_fields)
	{
		if (!field_line_map_.contains(field))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}

	auto content_length = field_line_map_.find("Content-Length");
	auto transfer_encoding = field_line_map_.find("Transfer-Encoding");
	const bool has_content_length = content_length != field_line_map_.end();
	const bool has_transfer_encoding = transfer_encoding != field_line_map_.end();
	if (has_transfer_encoding)
	{
		if (transfer_encoding->second.size() != 1 || transfer_encoding->second.at(0) != "chunked")
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		e_message_body_type_ = EMessageBody::CHUNKED;
	}
	else if (has_content_length)
	{
		if (content_length->second.size() != 1 || !isContentLength(content_length->second.at(0)))
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		extractContentLength();
		e_message_body_type_ = EMessageBody::CONTENT_LENGTH;
	}
	else
	{
		e_message_body_type_ = EMessageBody::NONE;
	}

	return true;
}

void HTTPRequest::extractContentLength() noexcept
{
	std::string_view strv = field_line_map_.find("Content-Length")->second.at(0);
	std::from_chars(strv.data(), strv.data() + strv.size(), content_length_);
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
	std::cerr << "You were not meant to reach this\n";
	return std::unexpected(EHTTPStatusCode::IM_A_TEAPOT);
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseEmptyBody() noexcept
{
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPRequest::parseContentLengthBody() noexcept
{
	std::size_t message_body_len = message_body_.length();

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

std::unordered_map<std::string_view, std::vector<std::string_view>, HTTPRequest::CaseInsensitiveHash, HTTPRequest::CaseInsensitiveEqual> HTTPRequest::getFieldLineMap() const
{
	return field_line_map_;
}

std::string_view HTTPRequest::getMessageBody() const
{
	return message_body_;
}

HTTPRequest::EMessageBody HTTPRequest::getMessageBodyType() const
{
	return e_message_body_type_;
}

std::size_t HTTPRequest::CaseInsensitiveHash::operator()(std::string_view str) const
{
	std::size_t hash = 0;
	for (const char chr : str)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		hash ^= std::hash<unsigned char>{}(ft::tolower(uchr)) + GOLDEN_RATIO + (hash << 6) + (hash >> 2);
	}
	return hash;
}

bool HTTPRequest::CaseInsensitiveEqual::operator()(std::string_view lhs, std::string_view rhs) const
{
	return std::ranges::equal(lhs, rhs,
		[](const char a, const char b)
		{
			const unsigned char ua = static_cast<unsigned char>(a);
			const unsigned char ub = static_cast<unsigned char>(b);
			return ft::tolower(ua) == ft::tolower(ub);
		});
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
	if (request_target_ == "hello.py")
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
			char childContent[100];
			read(fds[0], childContent, 100);
			std::cout << "CHILD CONTENT: '" << childContent << "'\n";
			// child content should be stored in response -> can contain headers & a body

			return;
		}
	}
	/** CGI TEST DONE, REAL CODE BELOW */

	std::ifstream infile((std::string)request_target_);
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
	 */

	if (!infile)
	{
		// std::cerr << "Error: " << std::strerror(errno) << "\n";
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

