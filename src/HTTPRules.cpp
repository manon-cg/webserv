#include "HTTPRules.hpp"
#include "http_utils.hpp"
#include <charconv>

#include <iostream>

/**
 * ABNF: `HTTP-message = start-line CRLF *( field-line CRLF ) CRLF [ message-body ]`
 *
 * @note `start-line` has been substituted with `request-line` as the former function is bugged.
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isHTTPMessage(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	const std::size_t first_crlf_pos = strv.find("\r\n");
	if (first_crlf_pos == std::string_view::npos) return false;

	const std::size_t start_line_start = 0;
	const std::size_t start_line_len = first_crlf_pos - start_line_start;
	const std::string_view start_line = strv.substr(start_line_start, start_line_len);
	auto ret = isRequestLine(start_line);
	if (!ret.has_value()) return std::unexpected(ret.error());
	if (ret.value() == false) return false;

	std::size_t idx = start_line_len + CRLF_LEN;

	while (true)
	{
		std::size_t crlf_pos = strv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos) return false;

		const std::size_t field_line_start = idx;
		const std::size_t field_line_len = crlf_pos - field_line_start;
		if (field_line_len == 0) break;

		const std::string_view field_line = strv.substr(field_line_start, field_line_len);
		ret = isFieldLine(field_line);
		if (!ret.has_value()) return std::unexpected(ret.error());
		if (!ret.value()) return false;

		idx = field_line_start + field_line_len + CRLF_LEN;
	}

	idx += CRLF_LEN;
	const std::size_t len = strv.length();

	if (idx != len)
	{
		const std::size_t message_body_start = idx;
		const std::size_t message_body_len = len - message_body_start;
		const std::string_view message_body = strv.substr(message_body_start, message_body_len);
		if (!isMessageBody(message_body)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	}

	return true;
}

/**
 * ABNF: `start-line = request-line / status-line`
 *
 * TODO: This function is bugged and does not work. Probably due to std::expected being at play here.
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isStartLine(std::string_view strv) noexcept
{
	auto ret = isRequestLine(strv);
	if (ret.has_value() && ret.value())
		return true;

	ret = isStatusLine(strv);
	if (ret.has_value() && ret.value())
		return true;

	return ret;
}

/**
 * ABNF: `message-body = *OCTET`
 */
bool HTTPRules::isMessageBody(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isOCTET(uchr))
		{
			return false;
		}
	}
	return true;
}


/**
 * ABNF: `request-line = method SP request-target SP HTTP-version`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isRequestLine(std::string_view strv) noexcept
{
	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	const std::size_t second_space_pos = ft::findnth(strv, ' ', 1);
	if (second_space_pos == std::string_view::npos) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	const std::size_t method_start = 0;
	const std::size_t method_len = first_space_pos;
	const std::string_view method = strv.substr(method_start, method_len);
	if (!isMethod(method)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	const std::string_view request_target = strv.substr(request_target_start, request_target_len);
	if (!isRequestTarget(request_target)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = strv.length() - http_version_start;
	const std::string_view http_version = strv.substr(http_version_start, http_version_len);
	if (!isHTTPVersion(http_version)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	return true;
}

/**
 * ABNF: `method = token`
 */
bool HTTPRules::isMethod(std::string_view strv) noexcept
{
	return isToken(strv);
}

/**
 * Current implementation only checks for the `origin-form`
 *
 * ABNF: `request-target = origin-form / absolute-form / authority-form / asterisk-form`
 */
bool HTTPRules::isRequestTarget(std::string_view strv) noexcept
{
	return isOriginForm(strv);
}

#include <iostream>

/**
 * ABNF: `origin-form = absolute-path [ "?" query ]`
 */
bool HTTPRules::isOriginForm(std::string_view strv) noexcept
{
	const std::size_t question_mark_pos = strv.find('?');
	if (question_mark_pos == std::string_view::npos)
	{
		return isAbsolutePath(strv);
	}
	else
	{
		const std::size_t absolute_path_len = question_mark_pos - 1;
		const std::string_view absolute_path = strv.substr(0, absolute_path_len);
		if (!isAbsolutePath(absolute_path))
		{
			return false;
		}
		const std::size_t query_component_pos = question_mark_pos + 1;
		const std::string_view query_component = strv.substr(query_component_pos);
		return isQuery(query_component);
	}
}

/**
 * ABNF: `absolute-path = 1*( "/" segment )`
 */
bool HTTPRules::isAbsolutePath(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (std::size_t segment_start = 0; segment_start < strv.length(); segment_start += 1)
	{
		if (strv[segment_start] != '/')
		{
			return false;
		}
		segment_start += 1;
		const std::size_t next_slash = strv.find('/', segment_start);
		if (next_slash == std::string_view::npos)
		{
			std::string_view segment = strv.substr(segment_start);
			if (!isSegment(segment))
			{
				return false;
			}
			segment_start = strv.length();
		}
		else
		{
			const std::size_t segment_len = next_slash - segment_start;
			const std::string_view segment = strv.substr(segment_start, segment_len);
			if (!isSegment(segment))
			{
				return false;
			}
			segment_start = next_slash - 1;
		}
	}
	return true;
}


/**
 * ABNF: `status-line = HTTP-version SP status-code SP [ reason-phrase ]`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isStatusLine(std::string_view strv) noexcept
{
	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	const std::size_t second_space_pos = ft::findnth(strv, ' ', 1);
	if (second_space_pos == std::string_view::npos) return false;

	const std::size_t http_version_start = 0;
	const std::size_t http_version_len = first_space_pos;
	const std::string_view http_version = strv.substr(http_version_start, http_version_len);
	if (!isHTTPVersion(http_version)) return false;

	const std::size_t status_code_start = first_space_pos + 1;
	const std::size_t status_code_len = second_space_pos - status_code_start - 1;
	const std::string_view status_code = strv.substr(status_code_start, status_code_len);
	auto ret = isStatusCode(status_code);
	if (!ret.has_value()) return std::unexpected(ret.error());
	if (!ret.value()) return false;

	if (second_space_pos + 1 != strv.length())
	{
		const std::size_t reason_phrase_start = second_space_pos + 1;
		const std::size_t reason_phrase_len = strv.length() - reason_phrase_start;
		const std::string_view reason_phrase = strv.substr(reason_phrase_start, reason_phrase_len);
		if (!isReasonPhrase(reason_phrase)) return false;
	}

	return true;
}

/**
 * ABNF: `status-code = 3DIGIT`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isStatusCode(std::string_view strv) noexcept
{
	if (strv.length() != 3) return false;

	// Commented it out as it is unnecessary, but mimics the rfc definition.
	// for (const char chr : strv)
	// {
	// 	const unsigned char uchr = static_cast<unsigned char>(chr);
	// 	if (!isDIGIT(uchr))
	// 	{
	// 		return false;
	// 	}
	// }

	if (!http::supported_status_codes.count(strv))
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	return true;
}

/**
 * ABNF: `reason-phrase = 1*( HTAB / SP / VCHAR / obs-text )`
 */
bool HTTPRules::isReasonPhrase(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!(isHTAB(uchr) || isSP(uchr) || isVCHAR(uchr) || isOBSText(uchr)))
		{
			return false;
		}
	}
	return true;
}


/**
 * ABNF: `HTTP-version = HTTP-name "/" DIGIT "." DIGIT`
 */
bool HTTPRules::isHTTPVersion(std::string_view strv) noexcept
{
	const std::size_t slash_pos = strv.find('/');
	if (slash_pos == std::string_view::npos) return false;

	const std::size_t dot_pos = strv.find('.', slash_pos + 1);
	if (dot_pos == std::string_view::npos) return false;

	const std::size_t http_name_len = slash_pos;
	const std::string_view http_name = strv.substr(0, http_name_len);
	if (!isHTTPName(http_name)) return false;

	const std::size_t major_digit_start = slash_pos + 1;
	const std::size_t major_digit_len = dot_pos - major_digit_start;
	if (major_digit_len != 1 || !isDIGIT(static_cast<unsigned char>(strv[major_digit_start])))
	{
		return false;
	}
	const std::size_t minor_digit_start = dot_pos + 1;
	const std::size_t minor_digit_len = strv.length() - minor_digit_start;
	if (minor_digit_len != 1 || !isDIGIT(static_cast<unsigned char>(strv[minor_digit_start])))
	{
		return false;
	}
	return true;
}

/**
 * ABNF: `HTTP-name = %s"HTTP`
 */
bool HTTPRules::isHTTPName(std::string_view strv) noexcept
{
	return strv == "HTTP";
}


/**
 * ABNF: `field-line = field-name ":" OWS field-value OWS`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isFieldLine(std::string_view strv) noexcept
{
	const std::size_t colon_pos = strv.find(':');
	if (colon_pos == std::string_view::npos) return false;

	const std::string_view field_name = strv.substr(0, colon_pos);
	if (!isFieldName(field_name)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	const std::size_t field_value_start = colon_pos + 1;
	const std::size_t field_value_len = strv.length() - field_value_start;
	const std::string_view field_value_raw = strv.substr(field_value_start, field_value_len);
	const std::string_view field_value_trimmed = trim(field_value_raw, " \t");
	return isFieldValue(field_value_trimmed);
}

/**
 * ABNF: `field-name = token`
 */
bool HTTPRules::isFieldName(std::string_view strv) noexcept
{
	return isToken(strv);
}

/**
 * ABNF: `field-value = *field-content`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isFieldValue(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	return isFieldContent(strv);
}

/**
 * ABNF: `field-content = field-vchar [ 1*( SP / HTAB / field-vchar ) field-vchar ]`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isFieldContent(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	if (!isFieldVChar(static_cast<unsigned char>(strv.front())))
		return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!(isSP(uchr) || isHTAB(uchr) || isFieldVChar(uchr)))
		{
			return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
		}
	}

	if (!isFieldVChar(static_cast<unsigned char>(strv.back())))
		return false;

	return true;
}

/**
 * ABNF: `field-vchar = VCHAR / obs-text`
 */
bool HTTPRules::isFieldVChar(unsigned char chr) noexcept
{
	return isVCHAR(chr) || isOBSText(chr);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

/**
 * ABNF: `obs-text = %x80-FF`
 */
bool HTTPRules::isOBSText(unsigned char chr) noexcept
{
	return chr >= 0x80 && chr <= 0xFF;
}

#pragma GCC diagnostic pop

/**
 * ABNF: `document-response = Content-Type [ Status ] *other-field NL response-body`
 */
bool HTTPRules::isDocumentResponse(std::string_view strv) noexcept
{
	std::size_t crlf_pos = strv.find("\r\n");
	if (crlf_pos == std::string_view::npos) return false;

	const std::size_t content_type_start = 0;
	const std::size_t content_type_len = crlf_pos - content_type_start;
	const std::string_view content_type_sv = strv.substr(content_type_start, content_type_len);
	if (!isContentType(content_type_sv))
		return false;

	std::size_t idx = content_type_len + CRLF_LEN;

	crlf_pos = strv.find("\r\n", idx);
	if (crlf_pos == std::string_view::npos) return false;

	const std::size_t status_start = idx;
	const std::size_t status_len = crlf_pos - status_start;
	const std::string_view status_sv = strv.substr(status_start, status_len);
	if (isStatus(status_sv))
		idx += status_len + CRLF_LEN;
	else if (!isOtherField(status_sv))
		return false;

	while (true)
	{
		std::size_t crlf_pos = strv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos) return false;

		const std::size_t other_field_start = idx;
		const std::size_t other_field_len = crlf_pos - other_field_start;
		if (other_field_len == 0) break;

		const std::string_view field_line = strv.substr(other_field_start, other_field_len);
		if (!isOtherField(field_line))
			return false;

		idx = other_field_start + other_field_len + CRLF_LEN;
	}

	idx += CRLF_LEN;
	const std::size_t len = strv.length();

	if (idx != len)
	{
		const std::size_t message_body_start = idx;
		const std::size_t message_body_len = len - message_body_start;
		const std::string_view message_body = strv.substr(message_body_start, message_body_len);
		if (!isMessageBody(message_body)) return false;
	}

	return true;
}

/**
 * ABNF: `Status = "Status:" status-code SP reason-phrase NL`
 */
bool HTTPRules::isStatus(std::string_view strv) noexcept
{
	const std::size_t colon_pos = strv.find(':');
	if (colon_pos == std::string_view::npos) return false;

	const std::size_t status_str_start = 0;
	const std::size_t status_str_len = colon_pos + 1;
	const std::string_view status_str_sv = strv.substr(status_str_start, status_str_len);
	if (status_str_sv != "Status:")
		return false;

	const std::size_t space_pos = strv.find(' ', status_str_start + status_str_len);
	if (space_pos == std::string_view::npos) return false;

	const std::size_t status_code_start = colon_pos + 1;
	const std::size_t status_code_len = space_pos- status_code_start;
	const std::string_view status_code_sv = strv.substr(status_code_start, status_code_len);
	auto ret = isStatusCode(status_code_sv);
	if (!(ret.has_value() && ret.value()))
		return false;

	const std::size_t crlf_pos = strv.find(' ', status_code_start + status_code_len);
	if (crlf_pos == std::string_view::npos) return false;

	const std::size_t reason_phrase_start = space_pos + 1;
	const std::size_t reason_phrase_len = crlf_pos - reason_phrase_start;
	const std::string_view reason_phrase_sv = strv.substr(reason_phrase_start, reason_phrase_len);
	if (!isReasonPhrase(reason_phrase_sv))
		return false;

	const std::string_view crlf = strv.substr(reason_phrase_start + reason_phrase_len, CRLF_LEN);
	if (!isCRLF(crlf)) return false;

	return true;
}

/**
 * ABNF: `extension-code = 3digit`
 *
 * It additionally checks if the status code is supported by us, so it can't be any 3 digit string.
 */
bool HTTPRules::isExtensionCode(std::string_view strv) noexcept
{
	// Kinda pointless to have those checks since only the last if check is enough.
	if (strv.length() != 3) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	if (!http::supported_status_codes.count(strv))
		return false;

	return true;
}

/**
 * ABNF: `reason-phrase = *TEXT`
 */
bool HTTPRules::isReasonPhraseCGI(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isTEXT(uchr))
			return false;
	}
	return true;
}

/**
 * ABNF: `other-field = protocol-field | extension-field`
 */
bool HTTPRules::isOtherField(std::string_view strv) noexcept
{
	return isProtocolField(strv) || isExtensionField(strv);
}

/**
 * ABNF: `protocol-field protocol-field  = generic-field= generic-field`
 */
bool HTTPRules::isProtocolField(std::string_view strv) noexcept
{
	return isGenericField(strv);
}

/**
 * ABNF: `extension-field = generic-field`
 */
bool HTTPRules::isExtensionField(std::string_view strv) noexcept
{
	return isGenericField(strv);
}

/**
 * ABNF: `generic-field = field-name ":" [ field-value ] NL`
 */
bool HTTPRules::isGenericField(std::string_view strv) noexcept
{
	const auto ret = isFieldLine(strv);
	if (!(ret.has_value() && ret.value())) return false;

	return true;
}

/**
 * ABNF: `response-body = *OCTET`
 */
bool HTTPRules::isResponseBody(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isOCTET(uchr))
		{
			return false;
		}
	}
	return true;
}

/**
 * ABNF: `TEXT = <any printable character>`
 */
bool HTTPRules::isTEXT(unsigned char chr) noexcept
{
	return chr >= 0x20 && chr <= 0x7E;
}


/**
 * ABNF: `Content-Type = media-type`
 */
bool HTTPRules::isContentType(std::string_view strv) noexcept
{
	return isMediaType(strv);
}

/**
 * ABNF: `media-type = type "/" subtype parameters`
 */
bool HTTPRules::isMediaType(std::string_view strv) noexcept
{
	const std::size_t slash_pos = strv.find('/');
	if (slash_pos == std::string_view::npos) return false;

	const std::size_t type_start = 0;
	const std::size_t type_len = slash_pos;
	const std::string_view type_sv = strv.substr(type_start, type_len);
	if (!isType(type_sv)) return false;

	const std::size_t subtype_start = slash_pos + 1;
	std::size_t idx = slash_pos + 1;
	while (isTChar(static_cast<unsigned char>(strv[idx])))
		idx += 1;
	const std::size_t subtype_len = idx - subtype_start;
	const std::string_view subtype_sv = strv.substr(subtype_start, subtype_len);
	if (!isSubtype(subtype_sv)) return false;

	if (idx == strv.length()) return true;

	const std::size_t parameters_start = idx;
	const std::size_t parameters_len = strv.length() - parameters_start;
	const std::string_view parameters_sv = strv.substr(parameters_start, parameters_len);
	if (!isParameters(parameters_sv)) return false;

	return true;
}

/**
 * ABNF: `type = token`
 */
bool HTTPRules::isType(std::string_view strv) noexcept
{
	return isToken(strv);
}

/**
 * ABNF: `subtype = token`
 */
bool HTTPRules::isSubtype(std::string_view strv) noexcept
{
	return isToken(strv);
}


/**
 * ABNF: `parameters = *( OWS ";" OWS [ parameter ] )`
 */
bool HTTPRules::isParameters(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	std::size_t idx = 0;
	const std::size_t len = strv.length();

	while (idx < len)
	{
		std::size_t semicolon_pos = strv.find(";", idx);
		if (semicolon_pos == std::string_view::npos) return false;

		std::size_t parameter_start = semicolon_pos + 1;
		std::size_t parameter_len;
		semicolon_pos = strv.find(";", parameter_start);
		if (semicolon_pos == std::string_view::npos)
		{
			parameter_len = len - parameter_start;
		}
		else
		{
			parameter_len = semicolon_pos - parameter_start;
		}
		std::string_view parameter_sv = strv.substr(parameter_start, parameter_len);
		std::string_view parameter_trimmed = trim(parameter_sv, " \t");
		idx += parameter_start + parameter_len;
		if (parameter_trimmed.empty())
			continue;

		if (!isParameter(parameter_trimmed)) return false;
	}

	return true;
}

/**
 * ABNF: `parameter = parameter-name "=" parameter-value`
 */
bool HTTPRules::isParameter(std::string_view strv) noexcept
{
	const std::size_t equal_pos = strv.find('=');
	if (equal_pos == std::string_view::npos) return false;

	const std::size_t parameter_name_start = 0;
	const std::size_t parameter_name_len = equal_pos;
	const std::string_view parameter_name_sv = strv.substr(parameter_name_start, parameter_name_len);
	if (!isParameterName(parameter_name_sv)) return false;

	const std::size_t parameter_value_start = equal_pos + 1;
	const std::size_t parameter_value_len = strv.length() - parameter_value_start;
	const std::string_view parameter_value_sv = strv.substr(parameter_value_start, parameter_value_len);
	if (!isParameterValue(parameter_value_sv)) return false;

	return true;
}

/**
 * ABNF: `parameter-name = token`
 */
bool HTTPRules::isParameterName(std::string_view strv) noexcept
{
	return isToken(strv);
}

/**
 * ABNF: `parameter-value = ( token / quoted-string )`
 */
bool HTTPRules::isParameterValue(std::string_view strv) noexcept
{
	return isToken(strv) || isQuotedString(strv);
}

/**
 * ABNF: `HTTP-date = IMF-fixdate / obs-date`
 */
bool HTTPRules::isHTTPDate(std::string_view strv) noexcept
{
	return isIMFFixdate(strv) || isOBSDate(strv);
}

/**
 * ABNF: `IMF-fixdate = day-name "," SP date1 SP time-of-day SP GMT`
 */
bool HTTPRules::isIMFFixdate(std::string_view strv) noexcept
{
	const std::size_t comma_pos = strv.find(',');
	if (comma_pos == std::string_view::npos) return false;

	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	// Technically the 4th since there's two more in date1, but we skip those for now.
	const std::size_t second_space_pos = ft::findnth(strv, ' ', 3);
	if (second_space_pos == std::string_view::npos) return false;

	const std::size_t third_space_pos = ft::findnth(strv, ' ', 4);
	if (third_space_pos == std::string_view::npos) return false;

	const std::size_t day_name_start = 0;
	const std::size_t day_name_len = first_space_pos - day_name_start;
	const std::string_view day_name_sv = strv.substr(day_name_start, day_name_len);
	if (!isDayName(day_name_sv)) return false;

	const std::size_t date1_start = first_space_pos + 1;
	const std::size_t date1_len = second_space_pos - date1_start;
	const std::string_view date1_sv = strv.substr(date1_start, date1_len);
	if (!isDate1(date1_sv)) return false;

	const std::size_t time_of_day_start = second_space_pos + 1;
	const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
	const std::string_view time_of_day_sv = strv.substr(time_of_day_start, time_of_day_len);
	if (!isTimeOfDay(time_of_day_sv)) return false;

	const std::size_t gmt_start = third_space_pos + 1;
	const std::size_t gmt_len = strv.length() - gmt_start;
	const std::string_view gmt_sv = strv.substr(gmt_start, gmt_len);
	if (!isGMT(gmt_sv)) return false;

	return true;
}

/**
 * ABNF: `obs-date = rfc850-date / asctime-date`
 */
bool HTTPRules::isOBSDate(std::string_view strv) noexcept
{
	return isRfc850Date(strv) || isAsctimeDate(strv);
}

/**
 * ABNF: `day-name = %s"Mon" / %s"Tue" / %s"Wed" / %s"Thu" / %s"Fri" / %s"Sat" / %s"Sun"`
 */
bool HTTPRules::isDayName(std::string_view strv) noexcept
{
	return strv == "Mon" || strv == "Tue" || strv == "Wed"
		|| strv == "Thu" || strv == "Fri" || strv == "Sat"
		|| strv == "Sun";
}

/**
 * ABNF: `date1 = day SP month SP year`
 */
bool HTTPRules::isDate1(std::string_view strv) noexcept
{
	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	const std::size_t second_space_pos = ft::findnth(strv, ' ', 1);
	if (second_space_pos == std::string_view::npos) return false;

	const std::size_t day_start = 0;
	const std::size_t day_len = first_space_pos - day_start;
	const std::string_view day_sv = strv.substr(day_start, day_len);
	if (!isDay(day_sv)) return false;

	const std::size_t month_start = first_space_pos + 1;
	const std::size_t month_len = second_space_pos - month_start;
	const std::string_view month_sv = strv.substr(month_start, month_len);
	if (!isMonth(month_sv)) return false;

	const std::size_t year_start = second_space_pos + 1;
	const std::size_t year_len = strv.length() - year_start;
	const std::string_view year_sv = strv.substr(year_start, year_len);
	if (!isYear(year_sv)) return false;

	return true;
}

/**
 * ABNF: `day = 2DIGIT`
 */
bool HTTPRules::isDay(std::string_view strv) noexcept
{
	if (strv.length() != 2) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	return true;
}

/**
 * ABNF: `month = %s"Jan" / %s"Feb" / %s"Mar" / %s"Apr" / %s"May" / %s"Jun" / %s"Jul" / %s"Aug" / %s"Sep" / %s"Oct" / %s"Nov" / %s"Dec"`
 */
bool HTTPRules::isMonth(std::string_view strv) noexcept
{
	return strv == "Jan" || strv == "Feb" || strv == "Mar"
		|| strv == "Apr" || strv == "May" || strv == "Jun"
		|| strv == "Jul" || strv == "Aug" || strv == "Sep"
		|| strv == "Oct" || strv == "Nov" || strv == "Dec";
}

/**
 * ABNF: `year = 4DIGIT`
 */
bool HTTPRules::isYear(std::string_view strv) noexcept
{
	if (strv.length() != 4) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	return true;
}

/**
 * ABNF: `GMT = %s"GMT"`
 */
bool HTTPRules::isGMT(std::string_view strv) noexcept
{
	return strv == "GMT";
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

/**
 * ABNF: `time-of-day = hour ":" minute ":" second`
 */
bool HTTPRules::isTimeOfDay(std::string_view strv) noexcept
{
	const std::size_t first_colon_pos = ft::findnth(strv, ':', 0);
	if (first_colon_pos == std::string_view::npos) return false;

	const std::size_t second_colon_pos = ft::findnth(strv, ':', 1);
	if (second_colon_pos == std::string_view::npos) return false;

	std::size_t time_range;

	const std::size_t hour_start = 0;
	const std::size_t hour_len = first_colon_pos - hour_start;
	const std::string_view hour_sv = strv.substr(hour_start, hour_len);
	if (!isHour(hour_sv)) return false;
	const auto [hour_ptr, hour_error_code] = std::from_chars(hour_sv.data(), hour_sv.data() + hour_sv.size(), time_range);
	if (hour_error_code != std::errc() || hour_ptr != hour_sv.data() + hour_sv.size())
		return false;
	if (!(time_range >= 0 && time_range <= 23))
		return false;

	const std::size_t minute_start = first_colon_pos + 1;
	const std::size_t minute_len = second_colon_pos - minute_start;
	const std::string_view minute_sv = strv.substr(minute_start, minute_len);
	if (!isMinute(minute_sv)) return false;
	const auto [minute_ptr, minute_error_code] = std::from_chars(minute_sv.data(), minute_sv.data() + minute_sv.size(), time_range);
	if (minute_error_code != std::errc() || minute_ptr != minute_sv.data() + minute_sv.size())
		return false;
	if (!(time_range >= 0 && time_range <= 59))
		return false;

	const std::size_t second_start = second_colon_pos + 1;
	const std::size_t second_len = strv.length() - second_start;
	const std::string_view second_sv = strv.substr(second_start, second_len);
	if (!isSecond(second_sv)) return false;
	const auto [second_ptr, second_error_code] = std::from_chars(second_sv.data(), second_sv.data() + second_sv.size(), time_range);
	if (second_error_code != std::errc() || second_ptr != second_sv.data() + second_sv.size())
		return false;
	if (!(time_range >= 0 && time_range <= 60))
		return false;

	return true;
}

#pragma GCC diagnostic pop

/**
 * ABNF: `hour = 2DIGIT`
 */
bool HTTPRules::isHour(std::string_view strv) noexcept
{
	if (strv.length() != 2) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	return true;
}

/**
 * ABNF: `minute = 2DIGIT`
 */
bool HTTPRules::isMinute(std::string_view strv) noexcept
{
	if (strv.length() != 2) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	return true;
}

/**
 * ABNF: `second = 2DIGIT`
 */
bool HTTPRules::isSecond(std::string_view strv) noexcept
{
	if (strv.length() != 2) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
			return false;
	}

	return true;
}

/**
 * ABNF: `rfc850-date = day-name-l "," SP date2 SP time-of-day SP GMT`
 */
bool HTTPRules::isRfc850Date(std::string_view strv) noexcept
{
	const std::size_t comma_pos = strv.find(',');
	if (comma_pos == std::string_view::npos) return false;

	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	const std::size_t second_space_pos = ft::findnth(strv, ' ', 1);
	if (second_space_pos == std::string_view::npos) return false;

	const std::size_t third_space_pos = ft::findnth(strv, ' ', 2);
	if (third_space_pos == std::string_view::npos) return false;

	const std::size_t day_name_start = 0;
	const std::size_t day_name_len = first_space_pos - day_name_start;
	const std::string_view day_name_sv = strv.substr(day_name_start, day_name_len);
	if (!isDayNameL(day_name_sv)) return false;

	const std::size_t date2_start = first_space_pos + 1;
	const std::size_t date2_len = second_space_pos - date2_start;
	const std::string_view date2_sv = strv.substr(date2_start, date2_len);
	if (!isDate2(date2_sv)) return false;

	const std::size_t time_of_day_start = second_space_pos + 1;
	const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
	const std::string_view time_of_day_sv = strv.substr(time_of_day_start, time_of_day_len);
	if (!isTimeOfDay(time_of_day_sv)) return false;

	const std::size_t gmt_start = third_space_pos + 1;
	const std::size_t gmt_len = strv.length() - gmt_start;
	const std::string_view gmt_sv = strv.substr(gmt_start, gmt_len);
	if (!isGMT(gmt_sv)) return false;

	return true;
}

/**
 * ABNF: `asctime-date = day-name SP date3 SP time-of-day SP year`
 */
bool HTTPRules::isAsctimeDate(std::string_view strv) noexcept
{
	const std::size_t first_space_pos = ft::findnth(strv, ' ', 0);
	if (first_space_pos == std::string_view::npos) return false;

	const std::size_t day_name_start = 0;
	const std::size_t day_name_len = first_space_pos - day_name_start;
	const std::string_view day_name_sv = strv.substr(day_name_start, day_name_len);
	if (!isDayName(day_name_sv)) return false;

	bool four_sp = true;
	std::size_t third_space_pos = ft::findnth(strv, ' ', 3);
	if (third_space_pos == std::string_view::npos)
	{
		four_sp = false;
		third_space_pos = ft::findnth(strv, ' ', 2);
		if (third_space_pos == std::string_view::npos) return false;
	}
	std::size_t second_space_pos;
	if (four_sp)
	{
		second_space_pos = ft::findnth(strv, ' ', 2);
		if (second_space_pos == std::string_view::npos) return false;
	}
	else
	{
		second_space_pos = ft::findnth(strv, ' ', 1);
		if (second_space_pos == std::string_view::npos) return false;
	}

	const std::size_t date1_start = first_space_pos + 1;
	const std::size_t date1_len = second_space_pos - date1_start;
	const std::string_view date1_sv = strv.substr(date1_start, date1_len);
	if (!isDate1(date1_sv)) return false;

	const std::size_t time_of_day_start = second_space_pos + 1;
	const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
	const std::string_view time_of_day_sv = strv.substr(time_of_day_start, time_of_day_len);
	if (!isTimeOfDay(time_of_day_sv)) return false;

	const std::size_t year_start = third_space_pos + 1;
	const std::size_t year_len = strv.length() - year_start;
	const std::string_view year_sv = strv.substr(year_start, year_len);
	if (!isYear(year_sv)) return false;

	return true;
}

/**
 * ABNF: `date2 = day "-" month "-" 2DIGIT`
 */
bool HTTPRules::isDate2(std::string_view strv) noexcept
{
	const std::size_t first_hyphen_pos = ft::findnth(strv, '-', 0);
	if (first_hyphen_pos == std::string_view::npos) return false;

	const std::size_t second_hyphen_pos = ft::findnth(strv, '-', 1);
	if (second_hyphen_pos == std::string_view::npos) return false;

	const std::size_t day_start = 0;
	const std::size_t day_len = first_hyphen_pos - day_start;
	const std::string_view day_sv = strv.substr(day_start, day_len);
	if (!isDay(day_sv)) return false;

	const std::size_t month_start = first_hyphen_pos + 1;
	const std::size_t month_len = second_hyphen_pos - month_start;
	const std::string_view month_sv = strv.substr(month_start, month_len);
	if (!isMonth(month_sv)) return false;

	const std::size_t short_year_start = second_hyphen_pos + 1;
	const std::size_t short_year_len = strv.length() - short_year_start;
	if (short_year_len != 2) return false;
	const unsigned char chr0 = static_cast<unsigned char>(day_sv[0]);
	const unsigned char chr1 = static_cast<unsigned char>(day_sv[1]);
	if (!(isDIGIT(chr0) && isDIGIT(chr1)))
		return false;

	return true;
}

/**
 * ABNF: `day-name-l = %s"Monday" / %s"Tuesday" / %s"Wednesday" / %s"Thursday" / %s"Friday" / %s"Saturday" / %s"Sunday"`
 */
bool HTTPRules::isDayNameL(std::string_view strv) noexcept
{
	return strv == "Monday" || strv == "Tuesday" || strv == "Wednesday"
		|| strv == "Thursday" || strv == "Friday" || strv == "Saturday"
		|| strv == "Sunday";
}

/**
 * ABNF: `date3 = month SP ( 2DIGIT / ( SP 1DIGIT ))`
 */
bool HTTPRules::isDate3(std::string_view strv) noexcept
{
	const std::size_t space_pos = strv.find(' ');
	if (space_pos == std::string_view::npos) return false;

	const std::size_t month_start = 0;
	const std::size_t month_len = space_pos - month_start;
	const std::string_view month_sv = strv.substr(month_start, month_len);
	if (!isMonth(month_sv)) return false;

	const std::size_t day_start = space_pos + 1;
	const std::size_t day_len = strv.length() - day_start;
	if (day_len != 2) return false;
	const std::string_view day_sv = strv.substr(day_start, day_len);
	const unsigned char chr0 = static_cast<unsigned char>(day_sv[0]);
	const unsigned char chr1 = static_cast<unsigned char>(day_sv[1]);
	if (!((isSP(chr0) || isDIGIT(chr0)) && isDIGIT(chr1)))
		return false;

	return true;
}


/**
 * ABNF: `query = *( pchar / "/" / "?" )`
 */
bool HTTPRules::isQuery(std::string_view strv) noexcept
{
	for (std::size_t idx = 0; idx < strv.length(); idx += 1)
	{
		if (idx + 2 < strv.length() && isPctEncoded(strv.substr(idx)))
		{
			idx += 3;
			continue;
		}
		unsigned char chr = static_cast<unsigned char>(strv[idx]);
		if (isPcharChar(chr) || chr == '/' || chr == '?')
		{
			idx += 1;
			continue;
		}

		return false;
	}

	return true;
}

/**
 * ABNF: `fragment = *( pchar / "/" / "?" )`
 */
bool HTTPRules::isFragment(std::string_view strv) noexcept
{
	return isQuery(strv);
}

/**
 * ABNF: `segment = *pchar`
 */
bool HTTPRules::isSegment(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	for (std::size_t idx = 0; idx < strv.length(); idx += 1)
	{
		const unsigned char uchr = static_cast<unsigned char>(strv[idx]);
		if (uchr == '%')
		{
			const std::size_t pct_start = idx;
			constexpr std::size_t pct_len = 3;
			std::string_view pct_sv = strv.substr(pct_start, pct_len);
			if (!isPctEncoded(pct_sv))
				return false;

			idx += 3;
		}
		else
		{
			if (!isPcharChar(uchr))
				return false;

			idx += 1;
		}
	}

	return true;
}

/**
 * ABNF: `pchar = unreserved / pct-encoded / sub-delims / ":" / "@"`
 */
bool HTTPRules::isPchar(std::string_view strv) noexcept
{
	if (strv.length() != 3 && isPctEncoded(strv)) return true;

	return isPcharChar(static_cast<unsigned char>(strv.front()));
}

/**
 * Does not check pct-encoded as that requires multiple characters.
 */
bool HTTPRules::isPcharChar(unsigned char chr) noexcept
{
	return isUnreserved(chr) || isSubDelims(chr) || chr == ':' || chr == '@';
}

/**
 * ABNF: `pct-encoded = "%" HEXDIG HEXDIG`
 */
bool HTTPRules::isPctEncoded(std::string_view strv) noexcept
{
	if (strv.length() != 3) return false;

	const unsigned char chr0 = static_cast<unsigned char>(strv[0]);
	const unsigned char chr1 = static_cast<unsigned char>(strv[1]);
	const unsigned char chr2 = static_cast<unsigned char>(strv[2]);
	return chr0 == '%' && isHEXDIG(chr1) && isHEXDIG(chr2);
}


/**
 * ABNF: `chunked-body = *chunk last-chunk trailer-section CRLF`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isChunkedBody(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	std::size_t idx = 0;
	const std::size_t len = strv.length();

	while (true)
	{
		if (static_cast<unsigned char>(strv.substr(idx, len - idx).empty())) return false;
		if (!isHEXDIG(static_cast<unsigned char>(strv[idx]))) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		const std::size_t chunk_start = idx;

		while (idx < len && isHEXDIG(static_cast<unsigned char>(strv[idx])))
			idx += 1;

		const std::size_t chunk_size_len = idx - chunk_start;
		const std::string_view chunk_size = strv.substr(chunk_start, chunk_size_len);
		auto chunk_size_dec = hexToDec(chunk_size);
		if (!chunk_size_dec) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

		const std::size_t crlf_pos = strv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos) return false;

		if (chunk_size_dec.value() == 0)
		{
			const std::size_t last_chunk_len = crlf_pos + CRLF_LEN - chunk_start;
			const std::string_view last_chunk = strv.substr(chunk_start, last_chunk_len);
			auto ret = isLastChunk(last_chunk);
			if (!ret.has_value()) return std::unexpected(ret.error());
			if (!ret.value()) return false;

			const std::string_view last_crlf = strv.substr(len - CRLF_LEN);
			if (!isCRLF(last_crlf)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

			const std::size_t trailer_section_start = chunk_start + last_chunk_len;
			const std::size_t trailer_section_len = len - CRLF_LEN - trailer_section_start;
			const std::string_view trailer_section = strv.substr(trailer_section_start, trailer_section_len);
			ret = isTrailerSection(trailer_section);
			if (!ret) return false;

			break;
		}
		else
		{
			const std::size_t chunk_len = crlf_pos + CRLF_LEN + chunk_size_dec.value() + CRLF_LEN - chunk_start;
			const std::string_view chunk = strv.substr(chunk_start, chunk_len);
			if (!isChunk(chunk)) return false;
			idx = chunk_start + chunk_len;
		}
	}
	return true;
}

/**
 * ABNF: `chunk = chunk-size [ chunk-ext ] CRLF chunk-data CRLF`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isChunk(std::string_view strv) noexcept
{
	if (!isHEXDIG(static_cast<unsigned char>(strv.front()))) return false;

	std::size_t idx = 1;
	while (isHEXDIG(static_cast<unsigned char>(strv[idx])))
		idx += 1;

	const std::string_view chunk_size = strv.substr(0, idx);
	auto chunk_size_dec = hexToDec(chunk_size);
	if (!chunk_size_dec) return false;

	const std::size_t crlf_pos = strv.find("\r\n", idx);
	if (crlf_pos == std::string_view::npos) return false;

	const std::size_t chunk_ext_start = idx;
	const std::size_t chunk_ext_len = crlf_pos - idx;
	const std::string_view chunk_ext = strv.substr(chunk_ext_start, chunk_ext_len);
	if (!isChunkExt(chunk_ext)) return false;

	const std::size_t chunk_data_start = crlf_pos + CRLF_LEN;
	const std::size_t chunk_data_len = chunk_size_dec.value();
	const std::string_view chunk_data = strv.substr(chunk_data_start, chunk_data_len);
	if (chunk_data.length() != chunk_size_dec.value()) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);
	for (const char chr : chunk_data)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isOCTET(uchr)) return false;
	}

	const std::string_view crlf = strv.substr(chunk_data_start + chunk_data_len, CRLF_LEN);
	if (!isCRLF(crlf)) return false;

	return true;
}

/**
 * ABNF: `chunk-size = 1*HEXDIG`
 */
bool HTTPRules::isChunkSize(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isHEXDIG(uchr))
		{
			return false;
		}
	}
	return true;
}

/**
 * ABNF: `chunk-data = 1*OCTET`
 */
bool HTTPRules::isChunkData(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isOCTET(uchr))
		{
			return false;
		}
	}
	return true;
}

/**
 * ABNF: `last-chunk = 1*"0" [ chunk-ext ] CRLF`
 */
std::expected<bool, EHTTPStatusCode> HTTPRules::isLastChunk(std::string_view strv) noexcept
{
	if (strv.front() != '0') return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	std::size_t idx = 1;
	while (static_cast<unsigned char>(strv[idx]) == '0')
		idx += 1;

	const std::size_t chunk_ext_start = idx;
	std::size_t chunk_ext_len = strv.find_last_of("\r\n");
	if (chunk_ext_len == std::string_view::npos)
		return false;
	chunk_ext_len -= chunk_ext_start + 1;
	const std::string_view chunk_ext = strv.substr(chunk_ext_start, chunk_ext_len);
	if (!isChunkExt(chunk_ext)) return false;

	return true;
}

/**
 * ABNF: `chunk-ext = *( BWS ";" BWS chunk-ext-name [ BWS "=" BWS chunk-ext-val ] )`
 */
bool HTTPRules::isChunkExt(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	std::size_t idx = 0;
	const std::size_t len = strv.length();
	while (idx < len)
	{
		idx = skipBWS(strv, idx);
		if (idx == len) return true;

		if (static_cast<unsigned char>(strv[idx]) != ';') return false;
		idx += 1;

		idx = skipBWS(strv, idx);
		if (idx == len) return false;

		const std::size_t name_ext_start = idx;
		while (idx < len && isTChar(static_cast<unsigned char>(strv[idx])))
		{
			idx += 1;
		}
		if (idx == name_ext_start) return false;
		if (idx == len) return true;

		idx = skipBWS(strv, idx);

		unsigned char chr = static_cast<unsigned char>(strv[idx]);

		if (chr != '=') continue;

		idx += 1;
		idx = skipBWS(strv, idx);
		if (idx == len) return false;

		const std::size_t val_ext_start = idx;
		std::size_t val_ext_len;
		chr = static_cast<unsigned char>(strv[idx]);
		if (isDQUOTE(chr))
		{
			std::size_t closed_quote_pos = val_ext_start + 1;
			while (closed_quote_pos < len)
			{
				const unsigned char quoted_chr = static_cast<unsigned char>(strv[closed_quote_pos]);
				const unsigned char prev_chr = static_cast<unsigned char>(strv[closed_quote_pos - 1]);
				if (isDQUOTE(quoted_chr) && prev_chr != '\\')
				{
					val_ext_len = closed_quote_pos - val_ext_start + 1;
					break;
				}
				closed_quote_pos += 1;
			}
			if (closed_quote_pos == len) return false;
		}
		else
		{
			const std::size_t semicolon_pos = strv.find(';', val_ext_start);
			if (semicolon_pos == std::string_view::npos)
			{
				val_ext_len = len - val_ext_start;
			}
			else
			{
				val_ext_len = semicolon_pos - val_ext_start;
			}
		}
		const std::string_view val_ext = strv.substr(val_ext_start, val_ext_len);
		const std::string_view val_ext_trimmed = trim(val_ext, " \t");
		if (!isChunkExtVal(val_ext_trimmed)) return false;
		idx += val_ext_len;
	}
	return true;
}

/**
 * ABNF: `chunk-ext-name = token`
 */
bool HTTPRules::isChunkExtName(std::string_view strv) noexcept
{
	return isToken(strv);
}

/**
 * ABNF: `chunk-ext-val = token / quoted-string`
 */
bool HTTPRules::isChunkExtVal(std::string_view strv) noexcept
{
	return isToken(strv) || isQuotedString(strv);
}

/**
 * ABNF: `trailer-section = *( field-line CRLF )`
 */
bool HTTPRules::isTrailerSection(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	std::size_t idx = 0;
	const std::size_t len = strv.length();
	while (idx < len)
	{
		const std::size_t crlf_pos = strv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos) return false;

		const std::size_t field_line_start = idx;
		const std::size_t field_line_len = crlf_pos - idx;
		const std::string_view field_line = strv.substr(field_line_start, field_line_len);
		if (!isFieldLine(field_line)) return false;

		idx += field_line_len + CRLF_LEN;
	}

	return true;
}


bool HTTPRules::isContentLength(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isDIGIT(uchr))
		{
			return false;
		}
	}

	return true;
}


/**
 * ABNF: `quoted-string = DQUOTE *( qdtext / quoted-pair ) DQUOTE`
 */
bool HTTPRules::isQuotedString(std::string_view strv) noexcept
{
	if (strv.length() < 2) return false;

	const unsigned char chr_front = static_cast<unsigned char>(strv.front());
	const unsigned char chr_back = static_cast<unsigned char>(strv.back());
	if (!(isDQUOTE(chr_front) && isDQUOTE(chr_back))) return false;

	const std::string_view quoted_str = strv.substr(1, strv.length() - 2);
	std::size_t idx = 0;
	const std::size_t len = quoted_str.length();
	while (idx < len)
	{
		const unsigned char chr = static_cast<unsigned char>(quoted_str[idx]);

		if (chr == '\\')
		{
			if (idx + 1 >= len) return false;

			const unsigned char escaped_chr = static_cast<unsigned char>(quoted_str[idx + 1]);
			if (!(isHTAB(escaped_chr) || isSP(escaped_chr) || isVCHAR(escaped_chr) || isOBSText(escaped_chr)))
			{
				return false;
			}
			idx += 2;
		}
		else
		{
			if (!isQDText(chr))
			{
				return false;
			}
			idx += 1;
		}
	}
	return true;
}

/**
 * ABNF: `quoted-pair = "\" ( HTAB / SP / VCHAR / obs-text )`
 */
bool HTTPRules::isQuotedPair(std::string_view strv) noexcept
{
	if (strv.length() < 2) return false;

	const unsigned char chr0 = static_cast<unsigned char>(strv[0]);
	const unsigned char chr1 = static_cast<unsigned char>(strv[1]);
	return chr0 == '\\' && (isHTAB(chr1) || isSP(chr1) || isVCHAR(chr1) || isOBSText(chr1));
}

/**
 * ABNF: `qdtext = HTAB / SP / %x21 / %x23-5B / %x5D-7E / obs-text`
 */
bool HTTPRules::isQDText(unsigned char chr) noexcept
{
	return isHTAB(chr) || isSP(chr) || chr == 0x21
		|| (chr >= 0x23 && chr <= 0x5B) || (chr >= 0x5D && chr <= 0x7E)
		|| isOBSText(chr);
}


/**
 * ABNF: `token = 1*tchar`
 */
bool HTTPRules::isToken(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	for (const char chr : strv)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		if (!isTChar(uchr))
		{
			return false;
		}
	}
	return true;
}

/**
 * ABNF: `tchar = "!" / "#" / "$" / "%" / "&" / "'" / "*" / "+" / "-" / "." / "^" / "_" / "``" / "|" / "~" / DIGIT / ALPHA`
 */
bool HTTPRules::isTChar(unsigned char chr) noexcept
{
	return chr == '!' || chr == '#' || chr == '$' || chr == '%'
		|| chr == '&' || chr == '\'' || chr == '*' || chr == '+'
		|| chr == '-' || chr == '.' || chr == '^' || chr == '_'
		|| chr == '`' || chr == '|' || chr == '~' || chr == '#'
		|| isALPHA(chr) || isDIGIT(chr);
}


/**
 * ABNF: `OWS = *( SP / HTAB )`
 */
bool HTTPRules::isOWS(std::string_view strv) noexcept
{
	if (strv.empty()) return true;

	const unsigned char chr = static_cast<unsigned char>(strv.front());
	return isHTAB(chr) || isSP(chr);
}

/**
 * ABNF: `RWS = 1*( SP / HTAB )`
 */
bool HTTPRules::isRWS(std::string_view strv) noexcept
{
	if (strv.empty()) return false;

	return isOWS(strv);
}

/**
 * ABNF: `BWS = OWS`
 */
bool HTTPRules::isBWS(std::string_view strv) noexcept
{
	return isOWS(strv);
}


/**
 * ABNF: `ALPHA = %x41-5A / %x61-7A`
 */
bool HTTPRules::isALPHA(unsigned char chr) noexcept
{
	return (chr >= 0x41 && chr <= 0x5A) || (chr >= 0x61 && chr <= 0x7A);
}

/**
 * ABNF: `CR = %x0D`
 */
bool HTTPRules::isCR(unsigned char chr) noexcept
{
	return chr == 0x0D;
}

/**
 * ABNF: `CRLF = CR LF`
 */
bool HTTPRules::isCRLF(std::string_view strv) noexcept
{
	return strv == "\r\n";
}

/**
 * ABNF: `DIGIT = %x30-39`
 */
bool HTTPRules::isDIGIT(unsigned char chr) noexcept
{
	return chr >= 0x30 && chr <= 0x39;
}

/**
 * ABNF: `DQUOTE = %x22`
 */
bool HTTPRules::isDQUOTE(unsigned char chr) noexcept
{
	return chr == 0x22;
}

/**
 * According to RFC 5234 only uppercase is allowed, however RFC 9110 and RFC 9112 allow case-insensitivity.
 *
 * ABNF: `HEXDIG = DIGIT / "A" / "B" / "C" / "D" / "E" / "F"`
 */
bool HTTPRules::isHEXDIG(unsigned char chr) noexcept
{
	return isDIGIT(chr) || (chr >= 'A' && chr <= 'F') || (chr >= 'a' && chr <= 'f');
}

/**
 * ABNF: `HTAB = %x09`
 */
bool HTTPRules::isHTAB(unsigned char chr) noexcept
{
	return chr == 0x09;
}

/**
 * ABNF: `LF = %x0A`
 */
bool HTTPRules::isLF(unsigned char chr) noexcept
{
	return chr == 0x0A;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

/**
 * ABNF: `OCTET = %x00-%xFF`
 */
bool HTTPRules::isOCTET(unsigned char chr) noexcept
{
	return chr >= 0x00 && chr <= 0xFF;
}

#pragma GCC diagnostic pop

/**
 * ABNF: `SP = %x20`
 */
bool HTTPRules::isSP(unsigned char chr) noexcept
{
	return chr == 0x20;
}

/**
 * ABNF: `VCHAR = %x21-7E`
 */
bool HTTPRules::isVCHAR(unsigned char chr) noexcept
{
	return chr >= 0x21 && chr <= 0x7E;
}

/**
 * ABNF: `WSP = SP / HTAB`
 */
bool HTTPRules::isWSP(unsigned char chr) noexcept
{
	return isSP(chr) || isHTAB(chr);
}


/**
 * ABNF: `unreserved = ALPHA / DIGIT / "-" / "." / "_" / "~"`
 */
bool HTTPRules::isUnreserved(unsigned char chr) noexcept
{
	return isALPHA(chr) || isDIGIT(chr)
		|| chr == '-' || chr == '.' || chr == '_' || chr == '~';
}

/**
 * ABNF: `reserved = gen-delims / sub-delims`
 */
bool HTTPRules::isReserved(unsigned char chr) noexcept
{
	return isGenDelims(chr) || isSubDelims(chr);
}

/**
 * ABNF: `gen-delims = ":" / "/" / "?" / "#" / "[" / "]" / "@"`
 */
bool HTTPRules::isGenDelims(unsigned char chr) noexcept
{
	return chr == ':' || chr == '/' || chr == '?' || chr == '#'
		|| chr == '[' || chr == ']' || chr == '@';
}

/**
 * ABNF: `sub-delims = "!" / "$" / "&" / "'" / "(" / ")" / "*" / "+" / "," / ";" / "="`
 */
bool HTTPRules::isSubDelims(unsigned char chr) noexcept
{
	return chr == '!' || chr == '$' || chr == '&' || chr == '\''
		|| chr == '(' || chr == ')' || chr == '*' || chr == '+'
		|| chr == ',' || chr == ';' || chr == '=';
}


std::string_view HTTPRules::trim(std::string_view strv, std::string_view delimiters) noexcept
{
	const std::size_t first = strv.find_first_not_of(delimiters);
	if (first == std::string_view::npos)
	{
		return std::string_view{};
	}
	const std::size_t last = strv.find_last_not_of(delimiters);
	return strv.substr(first, last - first + 1);
}

std::size_t HTTPRules::skipBWS(std::string_view strv, std::size_t idx) noexcept
{
	while (idx < strv.length())
	{
		const unsigned char chr = static_cast<unsigned char>(strv[idx]);
		if (!(isSP(chr) || isHTAB(chr))) break;
		idx += 1;
	}
	return idx;
}

std::optional<std::size_t> HTTPRules::hexToDec(std::string_view strv) noexcept
{
	std::size_t dec;

	const auto [ptr, error_code] = std::from_chars(strv.data(), strv.data() + strv.size(), dec, 16);
	if (error_code != std::errc() || ptr != strv.data() + strv.size())
	{
		return std::nullopt;
	}
	return dec;
}
