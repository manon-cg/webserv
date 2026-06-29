#include "HTTPParser.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "colors.hpp"
#include "ft.hpp"
#include "http_utils.hpp"
#include "enum_utils.hpp"
#include "logger.hpp"
#include <assert.h>
#include <charconv>
#include <utility>

HTTPParser::HTTPParser(const std::string& request, int server_idx) :
	request_(request),
	server_idx_(server_idx)
{
}

HTTPParser::HTTPParser()
{
	logger::trace("Default HTTPParser Constructor");
}

bool HTTPParser::parse() noexcept
{
	if (!HTTPRules::isHTTPMessage(request_))
	{
		logger::error("Malformed HTTP Message");
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}

	// logger::debug("");
	// ft::printRaw(ft::getRaw(request_));

	logger::trace("Parsing request line");
	if (!parseRequestLine())
	{
		logger::debug("");
		ft::printRaw(ft::getRaw(request_line_));
		logger::error("Malformed Request Line");
		message_error_ = "Request start line could not be read properly.";
		return false;
	}

	logger::debug("");
	ft::printRaw(ft::getRaw(request_line_));

	logger::trace("Parsing field line");
	if (!parseFieldLine())
	{
		logger::debug("");
		ft::printRaw(ft::getRaw(field_line_));
		logger::error("Malformed Field Line");
		message_error_ = "Request field lines could not be read properly.";
		return false;
	}

	logger::debug("");
	ft::printRaw(ft::getRaw(field_line_));

	logger::debug("Parsing message body");
	if (!parseMessageBody())
	{
		// logger::debug("");
		// ft::printRaw(ft::getRaw(message_body_));
		logger::error("Malformed Message Body");
		message_error_ = "Request body could not be read properly.";
		message_body_ = "";
		return false;
	}

	// logger::debug("");
	// ft::printRaw(ft::getRaw(message_body_));

	// logger::debug("");
	// ft::printRaw(ft::getRaw(request_));

	return true;
}

bool HTTPParser::parseRequestLine() noexcept
{
	const std::size_t request_line_len = request_.find("\r\n");
	request_line_ = std::string_view(request_.data(), request_line_len);

	return extractMethod() && extractRequestTarget() && extractHTTPVersion();
}

bool HTTPParser::extractMethod() noexcept
{
	const std::size_t space_pos = request_line_.find(' ');
	const std::string_view method_str = request_line_.substr(0, space_pos);
	auto supported_methods_it = http::supported_methods.find(method_str);
	if (supported_methods_it != http::supported_methods.end())
	{
		e_method_ = supported_methods_it->second;
	}
	else
	{
		logger::error("Method not allowed: ", method_str);
		e_status_code_ = EHTTPStatusCode::METHOD_NOT_ALLOWED;
		return false;
	}

	return true;
}

bool HTTPParser::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	if (request_target_len > static_cast<std::size_t>(Config::uri_limit))
	{
		logger::error("Request target length above limit: ", request_target_len, " > ", Config::uri_limit);
		e_status_code_ = EHTTPStatusCode::URI_TOO_LONG;
		return false;
	}
	request_target_ = request_line_.substr(request_target_start, request_target_len);

	return true;
}

bool HTTPParser::extractHTTPVersion() noexcept
{
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	if (!http::supported_http_versions.contains(http_version_))
	{
		logger::error("Http version not supported: ", http_version_);
		e_status_code_ = EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED;
		return false;
	}

	return true;
}

bool HTTPParser::parseFieldLine() noexcept
{
	const std::size_t field_line_body_seperator_pos = request_.find("\r\n\r\n");
	const std::size_t field_line_start = request_line_.length() + HTTPRules::CRLF_LEN;
	const std::size_t field_line_len = field_line_body_seperator_pos - field_line_start + HTTPRules::CRLF_LEN;
	if (field_line_len > static_cast<std::size_t>(Config::serverVec_[server_idx_].getClientMaxBodySize()))
	{
		logger::error("Total field line length above limit: ",
					  field_line_.length(),
					  " > ",
					  Config::serverVec_[server_idx_].getClientMaxBodySize());
		e_status_code_ = EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE;
		return false;
	}
	field_line_ = std::string_view(request_.data() + field_line_start, field_line_len);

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
		if (http::unique_fields.contains(field_name) && field_line_map_.contains(field_name))
		{
			logger::error(field_name, " is not a unique field");
			e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
			return false;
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
			const std::string_view field_value_trimmed = ft::trim(field_value, " \t");
			// Value of Content-Type has special rules.
			if (!HTTPRules::isContentType(field_value_trimmed))
			{
				logger::error("Content-Type is malformed: '", field_value_trimmed, "'");
				e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
				return false;
			}
			extractFieldValueElements(field_name, field_value, ';');
		}
		else
		{
			extractFieldValueElements(field_name, field_value);
		}

		idx = crlf_pos + HTTPRules::CRLF_LEN;
	}

	if (!validateFieldLines()) return false;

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
		if (HTTPRules::isDQUOTE(chr))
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
			const std::string_view element_trimmed = ft::trim(element_raw, " \t");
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
		const std::string_view element_trimmed = ft::trim(element_raw, " \t");
		const std::string_view element_stripped = stripDoubleQuotes(element_trimmed);
		field_line_map_[field_name].push_back(element_stripped);
	}
}

std::string_view HTTPParser::stripDoubleQuotes(std::string_view quoted_string) noexcept
{
	if (quoted_string.length() < 2) return quoted_string;

	const unsigned char front_dquote = static_cast<unsigned char>(quoted_string.front());
	const unsigned char back_dquote = static_cast<unsigned char>(quoted_string.back());
	if (HTTPRules::isDQUOTE(front_dquote) && HTTPRules::isDQUOTE(back_dquote))
	{
		quoted_string.remove_prefix(1);
		quoted_string.remove_suffix(1);
	}

	return quoted_string;
}

bool HTTPParser::validateFieldLines() noexcept
{
	for (const std::string_view field : http::required_fields)
	{
		if (!field_line_map_.contains(field))
		{
			logger::error("Missing ", field, " as a field");
			e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
			return false;
		}
	}

	auto host_header = field_line_map_.find("Host");
	auto host_values = host_header->second;
	if (host_values.size() != 1)
	{
		logger::error("Expected Host value of size 1, got: ", host_values.size());
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}

	std::size_t hostname_start = 0;
	std::size_t hostname_len = host_values.at(0).find(':', hostname_start);
	if (hostname_len == std::string_view::npos)
	{
		logger::error("Host missing field value");
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}
	std::string_view hostname_sv = host_values.at(0).substr(hostname_start, hostname_len);
	if (hostname_sv != Config::serverVec_[server_idx_].getHostname())
	{
		logger::error("Expected ", Config::serverVec_[server_idx_].getHostname(), ", got: ", hostname_sv);
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}

	std::size_t port_start = hostname_start + hostname_len + 1;
	std::size_t port_len = host_values.at(0).size() - port_start;
	std::string_view port_sv = host_values.at(0).substr(port_start, port_len);
	int port;
	auto [port_ptr, port_error] = std::from_chars(port_sv.begin(), port_sv.end(), port);
	if (port_error != std::errc() || port_ptr != port_sv.end() || port != Config::serverVec_[server_idx_].getListen())
	{
		logger::error("Malformed port_sv: ", port_sv);
		if (port != Config::serverVec_[server_idx_].getListen())
		{
			logger::error("Expected ", Config::serverVec_[server_idx_].getListen(), ", got: ", port);
		}
		return false;
	}

	// Transfer-Encoding takes precedence over Content-Length if both are provided.
	auto content_length = field_line_map_.find("Content-Length");
	auto transfer_encoding = field_line_map_.find("Transfer-Encoding");
	const bool has_content_length = content_length != field_line_map_.end();
	const bool has_transfer_encoding = transfer_encoding != field_line_map_.end();
	if (has_transfer_encoding)
	{
		const auto& te_value = transfer_encoding->second;
		if (!(te_value.size() == 1 && ft::ciEqual(te_value.at(0), "chunked")))
		{
			if (te_value.size() != 1)
			{
				logger::error("Expected Transfer-Encoding of size 1, got: ", te_value.size());
			}
			if (!ft::ciEqual(te_value.at(0), "chunked"))
			{
				logger::error("Expected chunked, got: ", te_value.at(0));
			}
			e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
			return false;
		}
		e_message_body_type_ = EMessageBody::CHUNKED;
	}
	else if (has_content_length)
	{
		const auto& cl_value = content_length->second;
		if (!(cl_value.size() == 1 && HTTPRules::isContentLength(cl_value.at(0))))
		{
			if (cl_value.size() != 1)
			{
				logger::error("Expected Content-Length of size 1, got: ", cl_value.size());
			}
			if (!HTTPRules::isContentLength(cl_value.at(0)))
			{
				logger::error("Expected only digits, got: ", cl_value.at(0));
			}
			e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
			return false;
		}
		std::string_view strv = field_line_map_.find("Content-Length")->second.at(0);
		std::from_chars(strv.data(), strv.data() + strv.size(), content_length_);
		e_message_body_type_ = EMessageBody::CONTENT_LENGTH;
	}
	else
	{
		e_message_body_type_ = EMessageBody::NONE;
		return true;
	}

	auto content_type = field_line_map_.find("Content-Type");
	if (content_type == field_line_map_.end())
	{
		logger::error("Missing Content-Type");
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}
	if (!http::supported_content_types.count(content_type->second.at(0)))
	{
		logger::error("Unsupported media type: ", content_type->second.at(0));
		e_status_code_ = EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE;
		return false;
	}

	return true;
}

bool HTTPParser::parseMessageBody() noexcept
{
	const std::size_t message_body_start = request_line_.size() + field_line_.size() + HTTPRules::CRLF_LEN * 2;
	switch (e_message_body_type_)
	{
		case EMessageBody::NONE: message_body_ = ""; break;
		case EMessageBody::CONTENT_LENGTH:
			message_body_ = std::string_view(request_.data() + message_body_start, content_length_);
			break;
		case EMessageBody::CHUNKED: message_body_ = std::string_view(request_.data() + message_body_start); break;
		default: logger::fatal("Unhandled Message body type"); break;
	}

	switch (e_message_body_type_)
	{
		case EMessageBody::NONE:
		{
			logger::debug("Parsing empty message body.");
			return parseEmptyBody();
		}
		case EMessageBody::CONTENT_LENGTH:
		{
			logger::debug("Parsing content_length message body.");
			return parseContentLengthBody();
		}
		case EMessageBody::CHUNKED:
		{
			logger::debug("Parsing chunked message body.");
			return parseChunkedBody();
		}
		default:
			logger::fatal("Unhandled Body type");
			e_status_code_ = EHTTPStatusCode::INTERNAL_SERVER_ERROR;
			break;
	}
	return false;
}

bool HTTPParser::parseEmptyBody() noexcept
{
	// I don't think there's any case where this can return anything else.
	return true;
}

bool HTTPParser::parseContentLengthBody() noexcept
{
	if (message_body_.length() > static_cast<std::size_t>(Config::serverVec_[server_idx_].getClientMaxBodySize()))
	{
		logger::error("Message body size above limit: ",
					  message_body_.length(),
					  " > ",
					  Config::serverVec_[server_idx_].getClientMaxBodySize());
		e_status_code_ = EHTTPStatusCode::CONTENT_TOO_LARGE;
		return false;
	}
	if (message_body_.length() < content_length_)
	{
		logger::error("Message body missing data. Expected ", content_length_, " got: ", message_body_.length());
		return false;
	}

	return true;
}

bool HTTPParser::parseChunkedBody() noexcept
{
	if (!HTTPRules::isChunkedBody(message_body_))
	{
		logger::error("Message body is not a chunked body");
		e_status_code_ = EHTTPStatusCode::BAD_REQUEST;
		return false;
	}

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
	request_location_ = location_config;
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

// void HTTPParser::handleRedirect(std::vector<LocationConfig> location_vec, std::string new_name)
// {
// 	logger::debug("Redirecting to ", new_name);
// 	for (LocationConfig& location : location_vec)
// 	{
// 		if (new_name == location.getName()) request_location_ = location;
// 	}
// }

/** Go through locations in locationVec, if their name matches the location
 * of the request, store that location config in the requestLocation_ variable.
 */
void HTTPParser::setLocation(std::vector<LocationConfig> location_vec)
{
	logger::debug("request_target_: ", request_target_);
	std::string requestLoc = request_target_.substr(0, ft::findnth(request_target_, '/', 1) - 1);
	logger::trace("Checking if '", requestLoc, "' is a valid location");
	for (LocationConfig& location : location_vec)
	{
		// std::cout << "Location: " << location.getName() << "\n";
		// std::cout << location.getName() << " vs " << requestLoc << "\n";
		if (requestLoc == location.getName())
		{
			valid_location_ = true;
			if (location.getReturn().second != "")
			{
				e_status_code_ = toStatusCode(location.getReturn().first);
				logger::debug("In set location, just set status to ", toString(e_status_code_));

			}
			else
				request_location_ = location;
			logger::trace("Matching location found");
			// request_location_->printLocation();
		}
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

std::string_view HTTPParser::getMessageBody() const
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
	// std::cerr << "now trying to return location\n";
	return request_location_;
}

bool HTTPParser::getValidLocation() const
{
	return valid_location_;
}

int HTTPParser::getServerIdx() const
{
	return server_idx_;
}
