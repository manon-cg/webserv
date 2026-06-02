#include "HTTPParser.hpp"
#include "LocationConfig.hpp"
#include "Config.hpp"
#include "colors.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include <assert.h>
#include <charconv>
#include <utility>

HTTPParser::HTTPParser(const std::string& request, int server_idx) :
	server_idx_(server_idx),
	request_(request),
	allowed_methods_(Config::serverVec_[server_idx].getMethods()),
	index_(Config::serverVec_[server_idx].getIndex()),
	upload_path_(Config::serverVec_[server_idx].getUploadPath()),
	auto_index_(Config::serverVec_[server_idx].getAutoindex())
{
}

void HTTPParser::appendMessageBody(std::string_view data) noexcept
{
	const std::size_t header_end = data.find("\r\n\r\n");
	if (header_end == std::string_view::npos) return;
	const std::size_t message_body_start = header_end + CRLF_LEN * 2;
	message_body_ = data.substr(message_body_start);
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parse(ERequestStatus e_request_status) noexcept
{
	e_request_status_ = e_request_status;
	std::expected<bool, EHTTPStatusCode> result;

	// No need to check twice if request_ is an invalid http message when we're at the message body.
	if (e_request_state_ != ERequestState::MESSAGE_BODY)
	{
		result = isHTTPMessage(request_);
		if (!result.has_value()) return std::unexpected(result.error());
		if (!result.value()) return false;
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

			std::cout << "going to parse req. line\n";
			result = checkResult(parseRequestLine());
			if (result != true)
			{
				message_error_ = "Request start line could not be read properly.";
				return result;
			}
			e_request_state_ = ERequestState::FIELD_LINE;

			[[fallthrough]];
		}
		case ERequestState::FIELD_LINE:
		{
			const std::size_t field_line_body_seperator_pos = request_.find("\r\n\r\n");
			const std::size_t field_line_start = request_line_.length() + CRLF_LEN;
			const std::size_t field_line_len = field_line_body_seperator_pos - field_line_start + CRLF_LEN;
			field_line_ = std::string_view(request_.data() + field_line_start, field_line_len);

			std::cout << "going to parse field line\n";
			result = checkResult(parseFieldLine());
			if (result != true)
			{
				message_error_ = "Request field lines could not be read properly.";
				return result;
			}
			e_request_state_ = ERequestState::MESSAGE_BODY;

			[[fallthrough]];
		}
		case ERequestState::MESSAGE_BODY:
		{
			std::cout << "going to parse body\n";
			result = checkResult(parseMessageBody());
			if (result != true)
			{
				message_error_ = "Request body could not be read properly.";
				return result;
			}
			e_request_state_ = ERequestState::END;

			break;
		}
		default: break;
	}

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::checkResult(std::expected<bool, EHTTPStatusCode> result) noexcept
{
	if (!result.has_value())
	{
		std::cout << "Parse error: " << toString(result.error()) << "\n";
		return std::unexpected(result.error());
	}
	if (!result.value() && e_request_status_ == ERequestStatus::TIMEOUT)
	{
		std::cout << "Parse timeout\n";
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}
	if (!result.value())
	{
		std::cout << "Parse incomplete\n";
		return false;
	}

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseRequestLine() noexcept
{
	auto result = extractMethod();
	if (!result.has_value()) return std::unexpected(result.error());

	result = extractRequestTarget();
	if (!result.has_value()) return std::unexpected(result.error());

	result = extractHTTPVersion();
	if (!result.has_value()) return std::unexpected(result.error());

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::extractMethod() noexcept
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

std::expected<bool, EHTTPStatusCode> HTTPParser::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;

	// TODO: IMPLEMENT THIS AGAIN! need to get access to max uri, which is not in config
	// if (request_target_len > static_cast<std::size_t>(Config::serverVec_[server_idx_]))
	// 	return std::unexpected(EHTTPStatusCode::URI_TOO_LONG);
	request_target_ = request_line_.substr(request_target_start, request_target_len);

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::extractHTTPVersion() noexcept
{
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	if (!http::supported_http_versions.count(http_version_))
		return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseFieldLine() noexcept
{
	if (field_line_.length() > static_cast<std::size_t>(Config::serverVec_[server_idx_].getClientMaxBodySize()))
		return std::unexpected(EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE);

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
		{
			std::cerr << "error: fields not unique\n";
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
		}

		idx = colon_pos + 1;

		const std::size_t crlf_pos = field_line_.find("\r\n", idx);
		const std::size_t field_value_start = idx;
		const std::size_t field_value_len = crlf_pos - field_value_start;
		const std::string_view field_value = field_line_.substr(field_value_start, field_value_len);

		// Value of Content-Type gets delimited by a `;` as opposed to a `,`
		// Using a case-insensitive string check, as `Content-Type` can be in any case.
		if (ft::ciEqual(field_name, "Content-Type"))
		{
			// Value of Content-Type has special rules.
			if (!isContentType(trim(field_value, " \t")))
			{
				std::cerr << "Error requeste parsing: Content type\n";
				return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
			}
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
	{
		std::cerr << "req parse error: field names has no value\n";
		return std::unexpected(required_field_names_ret.error());
	}
	return true;
}

void HTTPParser::extractFieldValueElements(std::string_view field_name, std::string_view field_value,
										   unsigned char delimiter) noexcept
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

std::string_view HTTPParser::stripDoubleQuotes(std::string_view quoted_string) noexcept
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

std::expected<bool, EHTTPStatusCode> HTTPParser::validateFieldLines() noexcept
{
	for (const std::string_view field : http::required_fields)
	{
		if (!field_line_map_.contains(field)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}
	auto host_header = field_line_map_.find("Host");
	auto host_values = host_header->second;
	std::cerr << "hostname validation\n";
	if (host_values.size() != 1) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	std::size_t hostname_start = 0;
	std::size_t hostname_len = host_values.at(0).find(':', hostname_start);
	std::cerr << "hostname validation 2\n";
	if (hostname_len == std::string_view::npos) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	std::string_view hostname_sv = host_values.at(0).substr(hostname_start, hostname_len);
	std::cerr << "hostname validation 3\n";
	if (hostname_sv != Config::serverVec_[server_idx_].getHostname())
	{
		// std::cerr << "Hostnmae sv: '" << hostname_sv << "' & hostname_ is: '" << hostname_ << "'\n";
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}


	std::cerr << "hostname SURVIVED\n";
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

		std::string_view strv = field_line_map_.find("Content-Length")->second.at(0);
		std::from_chars(strv.data(), strv.data() + strv.size(), content_length_);
		e_message_body_type_ = EMessageBody::CONTENT_LENGTH;
	}
	else
	{
		e_message_body_type_ = EMessageBody::NONE;
		return true;
	}

	std::cerr << "now going to check content-type\n";
	auto content_type = field_line_map_.find("Content-Type");
	if (content_type == field_line_map_.end()) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	if (!http::supported_content_types.count(content_type->second.at(0)))
		return std::unexpected(EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE);

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseMessageBody() noexcept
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
		default: assert(false && "Unreachable: unhandled EMessageBody value"); std::unreachable();
	}
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseEmptyBody() noexcept
{
	// I don't think there's any case where this can return anything else.
	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseContentLengthBody() noexcept
{
	if (message_body_.length() > static_cast<std::size_t>(Config::serverVec_[server_idx_].getClientMaxBodySize()))
		return std::unexpected(EHTTPStatusCode::CONTENT_TOO_LARGE);
	if (message_body_.length() < content_length_) return false;

	return true;
}

std::expected<bool, EHTTPStatusCode> HTTPParser::parseChunkedBody() noexcept
{
	auto message_body_ret = isChunkedBody(message_body_);
	if (!message_body_ret.has_value()) return std::unexpected(message_body_ret.error());
	if (!message_body_ret.value()) return false;

	return true;
}

void HTTPParser::print() const
{
	std::cout << GREEN "---HTTP REQUEST START---\n" RESET << request_ << "\n"
			  << RED "---HTTP REQUEST END---\n" RESET << GREEN "---START LINE BEGIN---\n" RESET << "Request Line:\t"
			  << request_line_ << "\n"
			  << "Method:\t\t" << toString(e_method_) << "\n"
			  << "Request Target:\t" << request_target_ << "\n"
			  << "HTTP Version:\t" << http_version_ << "\n"
			  << RED "---START LINE END---\n" RESET << GREEN "---FIELD LINE START---\n" RESET << "Field Lines:\n"
			  << field_line_ << "\n"
			  << BRIGHT_YELLOW << "MAPPED FIELD LINES START\n"
			  << RESET;
	for (auto field_line : field_line_map_)
	{
		std::cout << field_line.first << ": ";
		for (auto field_value : field_line.second)
		{
			std::cout << "[" << field_value << "] ";
		}
		std::cout << "\n";
	}
	std::cout << RED << "MAPPED FIELD LINES END\n"
			  << RESET << RED "---FIELD LINE END---\n" RESET << GREEN "---MESSAGE BODY START---\n" RESET
			  << message_body_ << "\n"
			  << RED "---MESSAGE BODY END---\n" RESET;
}

void HTTPParser::setLocationConfig(LocationConfig& location_config)
{
	request_location_ = &location_config;
}

void HTTPParser::setRequest(std::string_view request)
{
	request_ = request;
}

void HTTPParser::setMessageBody(std::string_view message_body)
{
	message_body_ = message_body;
}

void HTTPParser::setStatusCode(EHTTPStatusCode e_status_code)
{
	e_status_code_ = e_status_code;
}

void HTTPParser::setRequestStatus(ERequestStatus e_request_status)
{
	e_request_status_ = e_request_status;
}

/** Go through locations in locationVec, if their name matches the location
 * of the request, store that location config in the requestLocation_ variable.
 * Else: TODO?
 */
void HTTPParser::setLocation(std::vector<LocationConfig> locationVec_)
{
	// std::cout << "target: " << request_target_ << "\n";
	std::string requestLoc = request_target_.substr(0, ft::findnth(request_target_, '/', 1) - 1);
	// std::cout << "requestLoc = " << requestLoc << "\n";

	std::cout << "now going to check if '" << requestLoc << "' is a valid location.\n";

	for (LocationConfig& location : locationVec_)
	{
		// std::cout << "Location: " << location.getName() << "\n";
		// std::cout << location.getName() << " vs " << requestLoc << "\n";
		if (requestLoc == location.getName())
		{
			request_location_ = &location; // TODO: throw this into another function where we check returns!
			valid_location_ = true;
			std::cout << "found a matching location\n";
		}
		// TODO: do some handling for infinite return loop there as well !
	}
	requestLoc = {};
}

EHTTPStatusCode HTTPParser::getStatusCode() const
{
	return e_status_code_;
}

std::string_view HTTPParser::getRequestLine() const
{
	return request_line_;
}

EMethod HTTPParser::getMethod() const
{
	return e_method_;
}

std::string_view HTTPParser::getRequestTarget() const
{
	return request_target_;
}

std::string_view HTTPParser::getHTTPVersion() const
{
	return http_version_;
}

std::string_view HTTPParser::getFieldLine() const
{
	return field_line_;
}

std::unordered_map<std::string_view, std::vector<std::string_view>, ft::CaseInsensitiveHash, ft::CaseInsensitiveEqual>
	HTTPParser::getFieldLineMap() const
{
	return field_line_map_;
}

std::string HTTPParser::getMessageBody() const
{
	return message_body_;
}

std::string HTTPParser::getMessageError() const
{
	return message_error_;
}

EMessageBody HTTPParser::getMessageBodyType() const
{
	return e_message_body_type_;
}

std::size_t HTTPParser::getContentLength() const
{
	return content_length_;
}

LocationConfig HTTPParser::getLocation() const
{
	return *request_location_;
}

bool HTTPParser::getValidLocation() const
{
	return valid_location_;
}

std::vector<std::string> HTTPParser::getAllowedMethods() const
{
	return allowed_methods_;
}

std::string HTTPParser::getIndex() const
{
	return index_;
}

std::string HTTPParser::getUploadPath() const
{
	return upload_path_;
}

bool HTTPParser::getAutoIndex() const
{
	return auto_index_;
}
