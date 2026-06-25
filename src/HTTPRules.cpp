#include "HTTPRules.hpp"
#include "colors.hpp"
#include "http_utils.hpp"
#include "logger.hpp"
#include <charconv>
#include <iostream>

namespace
{
	std::size_t skipBWS(std::string_view sv, std::size_t idx) noexcept
	{
		while (idx < sv.length())
		{
			const unsigned char chr = static_cast<unsigned char>(sv[idx]);
			if (!(chr == 0x20 || chr == 0x09)) break;
			idx += 1;
		}
		return idx;
	}

	std::optional<std::size_t> hexToDec(std::string_view sv) noexcept
	{
		std::size_t dec;

		const auto [ptr, error_code] = std::from_chars(sv.data(), sv.data() + sv.size(), dec, 16);
		if (error_code != std::errc() || ptr != sv.data() + sv.size())
		{
			return std::nullopt;
		}
		return dec;
	}
} // namespace

namespace HTTPRules
{
	/**
	 * ABNF: `HTTP-message = start-line CRLF *( field-line CRLF ) CRLF [ message-body ]`
	 */
	bool isHTTPMessage(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty HTTPMessage");
			return false;
		}

		const std::size_t first_crlf_pos = sv.find("\r\n");
		if (first_crlf_pos == std::string_view::npos)
		{
			logger::error("Missing CRLF after start-line");
			return false;
		}

		const std::size_t start_line_start = 0;
		const std::size_t start_line_len = first_crlf_pos - start_line_start;
		const std::string_view start_line = sv.substr(start_line_start, start_line_len);
		if (!isStartLine(start_line))
		{
			logger::error("Malformed Start Line", start_line);
			return false;
		}

		std::size_t idx = start_line_len + CRLF_LEN;

		while (true)
		{
			std::size_t crlf_pos = sv.find("\r\n", idx);
			if (crlf_pos == std::string_view::npos)
			{
				logger::error("Missing CRLF after field-line");
				return false;
			}

			const std::size_t field_line_start = idx;
			const std::size_t field_line_len = crlf_pos - field_line_start;
			if (field_line_len == 0) break;

			const std::string_view field_line = sv.substr(field_line_start, field_line_len);
			if (!isFieldLine(field_line))
			{
				logger::error("Malformed field-line: ", field_line);
				return false;
			}

			idx = field_line_start + field_line_len + CRLF_LEN;
		}

		idx += CRLF_LEN;
		const std::size_t len = sv.length();

		if (idx != len)
		{
			const std::size_t message_body_start = idx;
			const std::size_t message_body_len = len - message_body_start;
			const std::string_view message_body = sv.substr(message_body_start, message_body_len);
			if (!isMessageBody(message_body))
			{
				logger::error("Malformed message-body");
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `start-line = request-line / status-line`
	 */
	bool isStartLine(std::string_view sv) noexcept
	{
		return isRequestLine(sv) || isStatusLine(sv);
	}

	/**
	 * ABNF: `message-body = *OCTET`
	 */
	bool isMessageBody(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isOCTET(uchr))
			{
				logger::error("Invalid octet: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `request-line = method SP request-target SP HTTP-version`
	 */
	bool isRequestLine(std::string_view sv) noexcept
	{
		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		const std::size_t second_space_pos = ft::findnth(sv, ' ', 1);
		if (second_space_pos == std::string_view::npos)
		{
			logger::error("Missing second SP");
			return false;
		}

		const std::size_t method_start = 0;
		const std::size_t method_len = first_space_pos;
		const std::string_view method = sv.substr(method_start, method_len);
		if (!isMethod(method))
		{
			logger::error("Malformed method: ", method);
			return false;
		}

		const std::size_t request_target_start = first_space_pos + 1;
		const std::size_t request_target_len = second_space_pos - request_target_start - 1;
		const std::string_view request_target = sv.substr(request_target_start, request_target_len);
		if (!isRequestTarget(request_target))
		{
			logger::error("Malformed request-target: ", request_target);
			return false;
		}

		const std::size_t http_version_start = second_space_pos;
		const std::size_t http_version_len = sv.length() - http_version_start;
		const std::string_view http_version = sv.substr(http_version_start, http_version_len);
		if (!isHTTPVersion(http_version))
		{
			logger::error("Malformed HTTP-version: ", http_version);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `method = token`
	 */
	bool isMethod(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * Current implementation only checks for the `origin-form`
	 *
	 * ABNF: `request-target = origin-form / absolute-form / authority-form / asterisk-form`
	 */
	bool isRequestTarget(std::string_view sv) noexcept
	{
		return isOriginForm(sv);
	}

#include <iostream>

	/**
	 * ABNF: `origin-form = absolute-path [ "?" query ]`
	 */
	bool isOriginForm(std::string_view sv) noexcept
	{
		const std::size_t question_mark_pos = sv.find('?');
		if (question_mark_pos == std::string_view::npos)
		{
			return isAbsolutePath(sv);
		}
		else
		{
			const std::size_t absolute_path_len = question_mark_pos - 1;
			const std::string_view absolute_path = sv.substr(0, absolute_path_len);
			if (!isAbsolutePath(absolute_path))
			{
				logger::error("Malformed absolute-path: ", absolute_path);
				return false;
			}
			const std::size_t query_component_pos = question_mark_pos + 1;
			const std::string_view query_component = sv.substr(query_component_pos);
			if (!isQuery(query_component))
			{
				logger::error("Malformed query: ", query_component);
				return false;
			}
			return true;
		}
	}

	/**
	 * ABNF: `absolute-path = 1*( "/" segment )`
	 */
	bool isAbsolutePath(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty path");
			return false;
		}

		for (std::size_t segment_start = 0; segment_start < sv.length(); segment_start += 1)
		{
			if (sv[segment_start] != '/')
			{
				logger::error("Expected '/' at position ", segment_start);
				return false;
			}
			segment_start += 1;
			const std::size_t next_slash = sv.find('/', segment_start);
			if (next_slash == std::string_view::npos)
			{
				std::string_view segment = sv.substr(segment_start);
				if (!isSegment(segment))
				{
					logger::error("Malformed segment: ", segment);
					return false;
				}
				segment_start = sv.length();
			}
			else
			{
				const std::size_t segment_len = next_slash - segment_start;
				const std::string_view segment = sv.substr(segment_start, segment_len);
				if (!isSegment(segment))
				{
					logger::error("Malformed segment: ", segment);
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
	bool isStatusLine(std::string_view sv) noexcept
	{
		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		const std::size_t second_space_pos = ft::findnth(sv, ' ', 1);
		if (second_space_pos == std::string_view::npos)
		{
			logger::error("Missing second SP");
			return false;
		}

		const std::size_t http_version_start = 0;
		const std::size_t http_version_len = first_space_pos;
		const std::string_view http_version = sv.substr(http_version_start, http_version_len);
		if (!isHTTPVersion(http_version))
		{
			logger::error("Malformed HTTP-version: ", http_version);
			return false;
		}

		const std::size_t status_code_start = first_space_pos + 1;
		const std::size_t status_code_len = second_space_pos - status_code_start - 1;
		const std::string_view status_code = sv.substr(status_code_start, status_code_len);
		if (!isStatusCode(status_code))
		{
			logger::error("Malformed status-code: ", status_code);
			return false;
		}

		if (second_space_pos + 1 != sv.length())
		{
			const std::size_t reason_phrase_start = second_space_pos + 1;
			const std::size_t reason_phrase_len = sv.length() - reason_phrase_start;
			const std::string_view reason_phrase = sv.substr(reason_phrase_start, reason_phrase_len);
			if (!isReasonPhrase(reason_phrase))
			{
				logger::error("Malformed reason-phrase: ", reason_phrase);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `status-code = 3DIGIT`
	 */
	bool isStatusCode(std::string_view sv) noexcept
	{
		if (sv.length() != 3)
		{
			logger::error("Expected 3 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		if (!http::supported_status_codes.count(sv))
		{
			logger::error("Unsupported status code: ", sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `reason-phrase = 1*( HTAB / SP / VCHAR / obs-text )`
	 */
	bool isReasonPhrase(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!(isHTAB(uchr) || isSP(uchr) || isVCHAR(uchr) || isOBSText(uchr)))
			{
				logger::error("Invalid character: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `HTTP-version = HTTP-name "/" DIGIT "." DIGIT`
	 */
	bool isHTTPVersion(std::string_view sv) noexcept
	{
		const std::size_t slash_pos = sv.find('/');
		if (slash_pos == std::string_view::npos)
		{
			logger::error("Missing '/'");
			return false;
		}

		const std::size_t dot_pos = sv.find('.', slash_pos + 1);
		if (dot_pos == std::string_view::npos)
		{
			logger::error("Missing '.' in version number");
			return false;
		}

		const std::size_t http_name_len = slash_pos;
		const std::string_view http_name = sv.substr(0, http_name_len);
		if (!isHTTPName(http_name))
		{
			logger::error("Malformed HTTP-name: ", http_name);
			return false;
		}

		const std::size_t major_digit_start = slash_pos + 1;
		const std::size_t major_digit_len = dot_pos - major_digit_start;
		if (major_digit_len != 1 || !isDIGIT(static_cast<unsigned char>(sv[major_digit_start])))
		{
			logger::error("Malformed major version digit");
			return false;
		}
		const std::size_t minor_digit_start = dot_pos + 1;
		const std::size_t minor_digit_len = sv.length() - minor_digit_start;
		if (minor_digit_len != 1 || !isDIGIT(static_cast<unsigned char>(sv[minor_digit_start])))
		{
			logger::error("Malformed minor version digit");
			return false;
		}
		return true;
	}

	/**
	 * ABNF: `HTTP-name = %s"HTTP`
	 */
	bool isHTTPName(std::string_view sv) noexcept
	{
		return sv == "HTTP";
	}

	/**
	 * ABNF: `field-line = field-name ":" OWS field-value OWS`
	 */
	bool isFieldLine(std::string_view sv) noexcept
	{
		const std::size_t colon_pos = sv.find(':');
		if (colon_pos == std::string_view::npos)
		{
			logger::error("Missing ':'");
			return false;
		}

		const std::size_t field_name_start = 0;
		const std::size_t field_name_len = colon_pos - field_name_start;
		const std::string_view field_name = sv.substr(field_name_start, field_name_len);
		if (!isFieldName(field_name))
		{
			logger::error("Malformed field-name: ", field_name);
			return false;
		}

		const std::size_t field_value_start = colon_pos + 1;
		const std::size_t field_value_len = sv.length() - field_value_start;
		const std::string_view field_value_raw = sv.substr(field_value_start, field_value_len);
		const std::string_view field_value_trimmed = ft::trim(field_value_raw, " \t");
		if (!isFieldValue(field_value_trimmed))
		{
			logger::error("Malformed field-value: ", field_value_trimmed);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `field-name = token`
	 */
	bool isFieldName(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * ABNF: `field-value = *field-content`
	 */
	bool isFieldValue(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		return isFieldContent(sv);
	}

	/**
	 * ABNF: `field-content = field-vchar [ 1*( SP / HTAB / field-vchar ) field-vchar ]`
	 */
	bool isFieldContent(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		if (!isFieldVChar(static_cast<unsigned char>(sv.front())))
		{
			logger::error("Does not start with field-vchar");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!(isSP(uchr) || isHTAB(uchr) || isFieldVChar(uchr)))
			{
				logger::error("Invalid character: ", uchr);
				return false;
			}
		}

		if (!isFieldVChar(static_cast<unsigned char>(sv.back())))
		{
			logger::error("Does not end with field-vchar");
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `field-vchar = VCHAR / obs-text`
	 */
	bool isFieldVChar(unsigned char chr) noexcept
	{
		return isVCHAR(chr) || isOBSText(chr);
	}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

	/**
	 * ABNF: `obs-text = %x80-FF`
	 */
	bool isOBSText(unsigned char chr) noexcept
	{
		return chr >= 0x80 && chr <= 0xFF;
	}

#pragma GCC diagnostic pop

	/**
	 * ABNF: `document-response = Content-Type [ Status ] *other-field NL response-body`
	 */
	bool isDocumentResponse(std::string_view sv) noexcept
	{
		std::size_t crlf_pos = sv.find("\r\n");
		if (crlf_pos == std::string_view::npos)
		{
			logger::error("Missing CRLF after Content-Type");
			return false;
		}

		const std::size_t content_type_start = 0;
		const std::size_t content_type_len = crlf_pos - content_type_start + CRLF_LEN;
		const std::string_view content_type_sv = sv.substr(content_type_start, content_type_len);
		if (!isContentTypeCGI(content_type_sv))
		{
			logger::error("Malformed Content-Type header");
			return false;
		}

		std::size_t idx = content_type_start + content_type_len;

		crlf_pos = sv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos)
		{
			logger::error("Missing CRLF after Status/other-field");
			return false;
		}

		const std::size_t status_start = idx;
		const std::size_t status_len = crlf_pos - status_start;
		const std::string_view status_sv = sv.substr(status_start, status_len);
		const bool is_status = isStatus(status_sv);
		if (is_status)
		{
			idx += status_len + CRLF_LEN;
		}
		else if (!isOtherField(status_sv))
		{
			logger::error("Expected Status or other-field, got: ", status_sv);
			return false;
		}

		if (!is_status)
		{
			logger::info("Ignore above error as other-field is good");
		}

		while (true)
		{
			std::size_t crlf_pos = sv.find("\r\n", idx);
			if (crlf_pos == std::string_view::npos)
			{
				logger::error("Missing CRLF after other-field");
				return false;
			}

			const std::size_t other_field_start = idx;
			const std::size_t other_field_len = crlf_pos - other_field_start;
			if (other_field_len == 0) break;

			const std::string_view field_line = sv.substr(other_field_start, other_field_len);
			if (!isOtherField(field_line))
			{
				logger::error("Malformed other-field: ", field_line);
				return false;
			}

			idx = other_field_start + other_field_len + CRLF_LEN;
		}

		idx += CRLF_LEN;
		const std::size_t len = sv.length();

		if (idx != len)
		{
			const std::size_t message_body_start = idx;
			const std::size_t message_body_len = len - message_body_start;
			const std::string_view message_body = sv.substr(message_body_start, message_body_len);
			if (!isMessageBody(message_body))
			{
				logger::error("Malformed response-body");
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `Content-Type = "Content-Type:" media-type NL`
	 */
	bool isContentTypeCGI(std::string_view sv) noexcept
	{
		const std::size_t colon_pos = sv.find(':');
		if (colon_pos == std::string_view::npos)
		{
			logger::error("Missing ':'");
			return false;
		}

		const std::size_t content_type_start = 0;
		const std::size_t content_type_len = colon_pos - content_type_start;
		const std::string_view content_type_sv = sv.substr(content_type_start, content_type_len);

		if (!ft::ciEqual(content_type_sv, "Content-Type"))
		{
			logger::error("Malformed Content-Type header: ", content_type_sv);
			return false;
		}
		logger::debug("MADE IT HERE 1");
		const std::size_t crlf_pos = sv.find("\r\n", colon_pos);
		if (crlf_pos == std::string_view::npos)
		{
			logger::error("Missing CRLF");
			return false;
		}

		const std::size_t media_type_start = colon_pos + 1;
		const std::size_t media_type_len = crlf_pos - media_type_start;
		const std::string_view media_type_sv = sv.substr(media_type_start, media_type_len);
		if (!isMediaType(media_type_sv))
		{
			logger::error("Malformed media-type: ", media_type_sv);
			return false;
		}

		if (crlf_pos + CRLF_LEN != sv.length())
		{
			logger::error("Trailing data after CRLF");
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `Status = "Status:" status-code SP reason-phrase NL`
	 */
	bool isStatus(std::string_view sv) noexcept
	{
		const std::size_t colon_pos = sv.find(':');
		if (colon_pos == std::string_view::npos)
		{
			logger::error("Missing ':'");
			return false;
		}

		const std::size_t status_str_start = 0;
		const std::size_t status_str_len = colon_pos + 1;
		const std::string_view status_str_sv = sv.substr(status_str_start, status_str_len);
		if (status_str_sv != "Status:")
		{
			logger::error("Expected 'Status:', got: ", status_str_sv);
			return false;
		}

		const std::size_t space_pos = sv.find(' ', status_str_start + status_str_len);
		if (space_pos == std::string_view::npos)
		{
			logger::error("Missing SP after status-code");
			return false;
		}

		const std::size_t status_code_start = colon_pos + 1;
		const std::size_t status_code_len = space_pos - status_code_start;
		const std::string_view status_code_sv = sv.substr(status_code_start, status_code_len);
		if (!isStatusCode(status_code_sv))
		{
			logger::error("Malformed status-code: ", status_code_sv);
			return false;
		}

		const std::size_t crlf_pos = sv.find(' ', status_code_start + status_code_len);
		if (crlf_pos == std::string_view::npos)
		{
			logger::error("Missing SP after reason-phrase");
			return false;
		}

		const std::size_t reason_phrase_start = space_pos + 1;
		const std::size_t reason_phrase_len = crlf_pos - reason_phrase_start;
		const std::string_view reason_phrase_sv = sv.substr(reason_phrase_start, reason_phrase_len);
		if (!isReasonPhrase(reason_phrase_sv))
		{
			logger::error("Malformed reason-phrase: ", reason_phrase_sv);
			return false;
		}

		if (crlf_pos + CRLF_LEN != sv.length())
		{
			logger::error("Trailing data after reason-phrase");
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `extension-code = 3digit`
	 *
	 * It additionally checks if the status code is supported by us, so it can't be any 3 digit string.
	 */
	bool isExtensionCode(std::string_view sv) noexcept
	{
		// Kinda pointless to have those checks since only the last if check is enough.
		if (sv.length() != 3)
		{
			logger::error("Expected 3 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		if (!http::supported_status_codes.count(sv))
		{
			logger::error("Unsupported status code: ", sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `reason-phrase = *TEXT`
	 */
	bool isReasonPhraseCGI(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isTEXT(uchr))
			{
				logger::error("Invalid TEXT character: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `other-field = protocol-field | extension-field`
	 */
	bool isOtherField(std::string_view sv) noexcept
	{
		return isProtocolField(sv) || isExtensionField(sv);
	}

	/**
	 * ABNF: `protocol-field = generic-field`
	 */
	bool isProtocolField(std::string_view sv) noexcept
	{
		return isGenericField(sv);
	}

	/**
	 * ABNF: `extension-field = generic-field`
	 */
	bool isExtensionField(std::string_view sv) noexcept
	{
		return isGenericField(sv);
	}

	/**
	 * ABNF: `generic-field = field-name ":" [ field-value ] NL`
	 */
	bool isGenericField(std::string_view sv) noexcept
	{
		logger::debug("Checking isGenericField for: ", sv);
		const std::size_t colon_pos = sv.find(':');
		if (colon_pos == std::string_view::npos)
		{
			logger::error("Missing ':'");
			return false;
		}

		const std::size_t field_name_start = 0;
		const std::size_t field_name_len = colon_pos - field_name_start;
		const std::string_view field_name_sv = sv.substr(field_name_start, field_name_len);
		if (!isFieldName(field_name_sv))
		{
			logger::error("Malformed field-name: ", field_name_sv);
			return false;
		}

		const std::size_t field_value_start = colon_pos + 1;
		const std::size_t field_value_len = sv.length() - field_value_start;
		const std::string_view field_value_raw = sv.substr(field_value_start, field_value_len);
		const std::string_view field_value_trimmed = ft::trim(field_value_raw, " \t");
		if (!isFieldValue(field_value_trimmed))
		{
			logger::error("Malformed field-value: ", field_value_trimmed);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `response-body = *OCTET`
	 */
	bool isResponseBody(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isOCTET(uchr))
			{
				logger::error("Invalid octet: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `TEXT = <any printable character>`
	 */
	bool isTEXT(unsigned char chr) noexcept
	{
		return chr >= 0x20 && chr <= 0x7E;
	}

	/**
	 * ABNF: `Content-Type = media-type`
	 */
	bool isContentType(std::string_view sv) noexcept
	{
		return isMediaType(sv);
	}

	/**
	 * ABNF: `media-type = type "/" subtype parameters`
	 */
	bool isMediaType(std::string_view sv) noexcept
	{
		std::cerr << "Media type being checked: '" << sv << "'\n";
		std::cerr << "Length: " << sv.length() << "\n";
		const std::size_t slash_pos = sv.find('/');
		if (slash_pos == std::string_view::npos)
		{
			logger::error("Missing '/'");
			return false;
		}

		const std::size_t type_start = 0;
		const std::size_t type_len = slash_pos;
		const std::string_view type_sv = sv.substr(type_start, type_len);
		if (!isType(type_sv))
		{
			logger::error("Malformed type: ", type_sv);
			return false;
		}

		const std::size_t subtype_start = slash_pos + 1;
		std::size_t idx = slash_pos + 1;
		while (isTChar(static_cast<unsigned char>(sv[idx]))) idx += 1;
		const std::size_t subtype_len = idx - subtype_start;
		const std::string_view subtype_sv = sv.substr(subtype_start, subtype_len);
		if (!isSubtype(subtype_sv))
		{
			logger::error("Malformed subtype: ", subtype_sv);
			return false;
		}

		if (idx == sv.length()) return true;

		const std::size_t parameters_start = idx;
		const std::size_t parameters_len = sv.length() - parameters_start;
		const std::string_view parameters_sv = sv.substr(parameters_start, parameters_len);
		if (!isParameters(parameters_sv))
		{
			logger::error("Malformed parameters: ", parameters_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `type = token`
	 */
	bool isType(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * ABNF: `subtype = token`
	 */
	bool isSubtype(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * ABNF: `parameters = *( OWS ";" OWS [ parameter ] )`
	 */
	bool isParameters(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		std::size_t idx = 0;
		const std::size_t len = sv.length();

		while (idx < len)
		{
			std::size_t semicolon_pos = sv.find(";", idx);
			if (semicolon_pos == std::string_view::npos)
			{
				logger::error("Missing ';'");
				return false;
			}

			std::size_t parameter_start = semicolon_pos + 1;
			std::size_t parameter_len;
			semicolon_pos = sv.find(";", parameter_start);
			if (semicolon_pos == std::string_view::npos)
			{
				parameter_len = len - parameter_start;
			}
			else
			{
				parameter_len = semicolon_pos - parameter_start;
			}
			std::string_view parameter_sv = sv.substr(parameter_start, parameter_len);
			std::string_view parameter_trimmed = ft::trim(parameter_sv, " \t");
			idx += parameter_start + parameter_len;
			if (parameter_trimmed.empty()) continue;

			if (!isParameter(parameter_trimmed))
			{
				logger::error("Malformed parameter: ", parameter_trimmed);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `parameter = parameter-name "=" parameter-value`
	 */
	bool isParameter(std::string_view sv) noexcept
	{
		const std::size_t equal_pos = sv.find('=');
		if (equal_pos == std::string_view::npos)
		{
			logger::error("Missing '='");
			return false;
		}

		const std::size_t parameter_name_start = 0;
		const std::size_t parameter_name_len = equal_pos;
		const std::string_view parameter_name_sv = sv.substr(parameter_name_start, parameter_name_len);
		if (!isParameterName(parameter_name_sv))
		{
			logger::error("Malformed parameter-name: ", parameter_name_sv);
			return false;
		}

		const std::size_t parameter_value_start = equal_pos + 1;
		const std::size_t parameter_value_len = sv.length() - parameter_value_start;
		const std::string_view parameter_value_sv = sv.substr(parameter_value_start, parameter_value_len);
		if (!isParameterValue(parameter_value_sv))
		{
			logger::error("Malformed parameter-value: ", parameter_value_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `parameter-name = token`
	 */
	bool isParameterName(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * ABNF: `parameter-value = ( token / quoted-string )`
	 */
	bool isParameterValue(std::string_view sv) noexcept
	{
		return isToken(sv) || isQuotedString(sv);
	}

	/**
	 * ABNF: `HTTP-date = IMF-fixdate / obs-date`
	 */
	bool isHTTPDate(std::string_view sv) noexcept
	{
		return isIMFFixdate(sv) || isOBSDate(sv);
	}

	/**
	 * ABNF: `IMF-fixdate = day-name "," SP date1 SP time-of-day SP GMT`
	 */
	bool isIMFFixdate(std::string_view sv) noexcept
	{
		const std::size_t comma_pos = sv.find(',');
		if (comma_pos == std::string_view::npos)
		{
			logger::error("Missing ','");
			return false;
		}

		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		// Technically the 4th since there's two more in date1, but we skip those for now.
		const std::size_t second_space_pos = ft::findnth(sv, ' ', 3);
		if (second_space_pos == std::string_view::npos)
		{
			logger::error("Missing SP before time-of-day");
			return false;
		}

		const std::size_t third_space_pos = ft::findnth(sv, ' ', 4);
		if (third_space_pos == std::string_view::npos)
		{
			logger::error("Missing SP before GMT");
			return false;
		}

		const std::size_t day_name_start = 0;
		const std::size_t day_name_len = first_space_pos - day_name_start;
		const std::string_view day_name_sv = sv.substr(day_name_start, day_name_len);
		if (!isDayName(day_name_sv))
		{
			logger::error("Malformed day-name: ", day_name_sv);
			return false;
		}

		const std::size_t date1_start = first_space_pos + 1;
		const std::size_t date1_len = second_space_pos - date1_start;
		const std::string_view date1_sv = sv.substr(date1_start, date1_len);
		if (!isDate1(date1_sv))
		{
			logger::error("Malformed date1: ", date1_sv);
			return false;
		}

		const std::size_t time_of_day_start = second_space_pos + 1;
		const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
		const std::string_view time_of_day_sv = sv.substr(time_of_day_start, time_of_day_len);
		if (!isTimeOfDay(time_of_day_sv))
		{
			logger::error("Malformed time-of-day: ", time_of_day_sv);
			return false;
		}

		const std::size_t gmt_start = third_space_pos + 1;
		const std::size_t gmt_len = sv.length() - gmt_start;
		const std::string_view gmt_sv = sv.substr(gmt_start, gmt_len);
		if (!isGMT(gmt_sv))
		{
			logger::error("Expected 'GMT', got: ", gmt_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `obs-date = rfc850-date / asctime-date`
	 */
	bool isOBSDate(std::string_view sv) noexcept
	{
		return isRfc850Date(sv) || isAsctimeDate(sv);
	}

	/**
	 * ABNF: `day-name = %s"Mon" / %s"Tue" / %s"Wed" / %s"Thu" / %s"Fri" / %s"Sat" / %s"Sun"`
	 */
	bool isDayName(std::string_view sv) noexcept
	{
		return sv == "Mon" || sv == "Tue" || sv == "Wed" || sv == "Thu" || sv == "Fri" || sv == "Sat" || sv == "Sun";
	}

	/**
	 * ABNF: `date1 = day SP month SP year`
	 */
	bool isDate1(std::string_view sv) noexcept
	{
		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		const std::size_t second_space_pos = ft::findnth(sv, ' ', 1);
		if (second_space_pos == std::string_view::npos)
		{
			logger::error("Missing second SP");
			return false;
		}

		const std::size_t day_start = 0;
		const std::size_t day_len = first_space_pos - day_start;
		const std::string_view day_sv = sv.substr(day_start, day_len);
		if (!isDay(day_sv))
		{
			logger::error("Malformed day: ", day_sv);
			return false;
		}

		const std::size_t month_start = first_space_pos + 1;
		const std::size_t month_len = second_space_pos - month_start;
		const std::string_view month_sv = sv.substr(month_start, month_len);
		if (!isMonth(month_sv))
		{
			logger::error("Malformed month: ", month_sv);
			return false;
		}

		const std::size_t year_start = second_space_pos + 1;
		const std::size_t year_len = sv.length() - year_start;
		const std::string_view year_sv = sv.substr(year_start, year_len);
		if (!isYear(year_sv))
		{
			logger::error("Malformed year: ", year_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `day = 2DIGIT`
	 */
	bool isDay(std::string_view sv) noexcept
	{
		if (sv.length() != 2)
		{
			logger::error("Expected 2 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `month = %s"Jan" / %s"Feb" / %s"Mar" / %s"Apr" / %s"May" / %s"Jun" / %s"Jul" / %s"Aug" / %s"Sep" / %s"Oct"
	 * / %s"Nov" / %s"Dec"`
	 */
	bool isMonth(std::string_view sv) noexcept
	{
		return sv == "Jan" || sv == "Feb" || sv == "Mar" || sv == "Apr" || sv == "May" || sv == "Jun" || sv == "Jul"
			|| sv == "Aug" || sv == "Sep" || sv == "Oct" || sv == "Nov" || sv == "Dec";
	}

	/**
	 * ABNF: `year = 4DIGIT`
	 */
	bool isYear(std::string_view sv) noexcept
	{
		if (sv.length() != 4)
		{
			logger::error("Expected 4 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `GMT = %s"GMT"`
	 */
	bool isGMT(std::string_view sv) noexcept
	{
		return sv == "GMT";
	}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

	/**
	 * ABNF: `time-of-day = hour ":" minute ":" second`
	 */
	bool isTimeOfDay(std::string_view sv) noexcept
	{
		const std::size_t first_colon_pos = ft::findnth(sv, ':', 0);
		if (first_colon_pos == std::string_view::npos)
		{
			logger::error("Missing first ':'");
			return false;
		}

		const std::size_t second_colon_pos = ft::findnth(sv, ':', 1);
		if (second_colon_pos == std::string_view::npos)
		{
			logger::error("Missing second ':'");
			return false;
		}

		std::size_t time_range;

		const std::size_t hour_start = 0;
		const std::size_t hour_len = first_colon_pos - hour_start;
		const std::string_view hour_sv = sv.substr(hour_start, hour_len);
		if (!isHour(hour_sv))
		{
			logger::error("Malformed hour: ", hour_sv);
			return false;
		}
		const auto [hour_ptr, hour_error_code] =
			std::from_chars(hour_sv.data(), hour_sv.data() + hour_sv.size(), time_range);
		if (hour_error_code != std::errc() || hour_ptr != hour_sv.data() + hour_sv.size())
		{
			logger::error("Failed to parse hour value");
			return false;
		}
		if (!(time_range >= 0 && time_range <= 23))
		{
			logger::error("Hour out of range [0,23]: ", time_range);
			return false;
		}

		const std::size_t minute_start = first_colon_pos + 1;
		const std::size_t minute_len = second_colon_pos - minute_start;
		const std::string_view minute_sv = sv.substr(minute_start, minute_len);
		if (!isMinute(minute_sv))
		{
			logger::error("Malformed minute: ", minute_sv);
			return false;
		}
		const auto [minute_ptr, minute_error_code] =
			std::from_chars(minute_sv.data(), minute_sv.data() + minute_sv.size(), time_range);
		if (minute_error_code != std::errc() || minute_ptr != minute_sv.data() + minute_sv.size())
		{
			logger::error("Failed to parse minute value");
			return false;
		}
		if (!(time_range >= 0 && time_range <= 59))
		{
			logger::error("Minute out of range [0,59]: ", time_range);
			return false;
		}

		const std::size_t second_start = second_colon_pos + 1;
		const std::size_t second_len = sv.length() - second_start;
		const std::string_view second_sv = sv.substr(second_start, second_len);
		if (!isSecond(second_sv))
		{
			logger::error("Malformed second: ", second_sv);
			return false;
		}
		const auto [second_ptr, second_error_code] =
			std::from_chars(second_sv.data(), second_sv.data() + second_sv.size(), time_range);
		if (second_error_code != std::errc() || second_ptr != second_sv.data() + second_sv.size())
		{
			logger::error("Failed to parse second value");
			return false;
		}
		if (!(time_range >= 0 && time_range <= 60))
		{
			logger::error("Second out of range [0,60]: ", time_range);
			return false;
		}

		return true;
	}

#pragma GCC diagnostic pop

	/**
	 * ABNF: `hour = 2DIGIT`
	 */
	bool isHour(std::string_view sv) noexcept
	{
		if (sv.length() != 2)
		{
			logger::error("Expected 2 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `minute = 2DIGIT`
	 */
	bool isMinute(std::string_view sv) noexcept
	{
		if (sv.length() != 2)
		{
			logger::error("Expected 2 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `second = 2DIGIT`
	 */
	bool isSecond(std::string_view sv) noexcept
	{
		if (sv.length() != 2)
		{
			logger::error("Expected 2 digits, got length ", sv.length());
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `rfc850-date = day-name-l "," SP date2 SP time-of-day SP GMT`
	 */
	bool isRfc850Date(std::string_view sv) noexcept
	{
		const std::size_t comma_pos = sv.find(',');
		if (comma_pos == std::string_view::npos)
		{
			logger::error("Missing ','");
			return false;
		}

		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		const std::size_t second_space_pos = ft::findnth(sv, ' ', 1);
		if (second_space_pos == std::string_view::npos)
		{
			logger::error("Missing SP before time-of-day");
			return false;
		}

		const std::size_t third_space_pos = ft::findnth(sv, ' ', 2);
		if (third_space_pos == std::string_view::npos)
		{
			logger::error("Missing SP before GMT");
			return false;
		}

		const std::size_t day_name_start = 0;
		const std::size_t day_name_len = first_space_pos - day_name_start;
		const std::string_view day_name_sv = sv.substr(day_name_start, day_name_len);
		if (!isDayNameL(day_name_sv))
		{
			logger::error("Malformed day-name-l: ", day_name_sv);
			return false;
		}

		const std::size_t date2_start = first_space_pos + 1;
		const std::size_t date2_len = second_space_pos - date2_start;
		const std::string_view date2_sv = sv.substr(date2_start, date2_len);
		if (!isDate2(date2_sv))
		{
			logger::error("Malformed date2: ", date2_sv);
			return false;
		}

		const std::size_t time_of_day_start = second_space_pos + 1;
		const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
		const std::string_view time_of_day_sv = sv.substr(time_of_day_start, time_of_day_len);
		if (!isTimeOfDay(time_of_day_sv))
		{
			logger::error("Malformed time-of-day: ", time_of_day_sv);
			return false;
		}

		const std::size_t gmt_start = third_space_pos + 1;
		const std::size_t gmt_len = sv.length() - gmt_start;
		const std::string_view gmt_sv = sv.substr(gmt_start, gmt_len);
		if (!isGMT(gmt_sv))
		{
			logger::error("Expected 'GMT', got: ", gmt_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `asctime-date = day-name SP date3 SP time-of-day SP year`
	 */
	bool isAsctimeDate(std::string_view sv) noexcept
	{
		const std::size_t first_space_pos = ft::findnth(sv, ' ', 0);
		if (first_space_pos == std::string_view::npos)
		{
			logger::error("Missing first SP");
			return false;
		}

		const std::size_t day_name_start = 0;
		const std::size_t day_name_len = first_space_pos - day_name_start;
		const std::string_view day_name_sv = sv.substr(day_name_start, day_name_len);
		if (!isDayName(day_name_sv))
		{
			logger::error("Malformed day-name: ", day_name_sv);
			return false;
		}

		bool four_sp = true;
		std::size_t third_space_pos = ft::findnth(sv, ' ', 3);
		if (third_space_pos == std::string_view::npos)
		{
			four_sp = false;
			third_space_pos = ft::findnth(sv, ' ', 2);
			if (third_space_pos == std::string_view::npos)
			{
				logger::error("Missing SP before year");
				return false;
			}
		}
		std::size_t second_space_pos;
		if (four_sp)
		{
			second_space_pos = ft::findnth(sv, ' ', 2);
			if (second_space_pos == std::string_view::npos)
			{
				logger::error("Missing SP before time-of-day");
				return false;
			}
		}
		else
		{
			second_space_pos = ft::findnth(sv, ' ', 1);
			if (second_space_pos == std::string_view::npos)
			{
				logger::error("Missing SP before time-of-day");
				return false;
			}
		}

		const std::size_t date1_start = first_space_pos + 1;
		const std::size_t date1_len = second_space_pos - date1_start;
		const std::string_view date1_sv = sv.substr(date1_start, date1_len);
		if (!isDate1(date1_sv))
		{
			logger::error("Malformed date1: ", date1_sv);
			return false;
		}

		const std::size_t time_of_day_start = second_space_pos + 1;
		const std::size_t time_of_day_len = third_space_pos - time_of_day_start;
		const std::string_view time_of_day_sv = sv.substr(time_of_day_start, time_of_day_len);
		if (!isTimeOfDay(time_of_day_sv))
		{
			logger::error("Malformed time-of-day: ", time_of_day_sv);
			return false;
		}

		const std::size_t year_start = third_space_pos + 1;
		const std::size_t year_len = sv.length() - year_start;
		const std::string_view year_sv = sv.substr(year_start, year_len);
		if (!isYear(year_sv))
		{
			logger::error("Malformed year: ", year_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `date2 = day "-" month "-" 2DIGIT`
	 */
	bool isDate2(std::string_view sv) noexcept
	{
		const std::size_t first_hyphen_pos = ft::findnth(sv, '-', 0);
		if (first_hyphen_pos == std::string_view::npos)
		{
			logger::error("Missing first '-'");
			return false;
		}

		const std::size_t second_hyphen_pos = ft::findnth(sv, '-', 1);
		if (second_hyphen_pos == std::string_view::npos)
		{
			logger::error("Missing second '-'");
			return false;
		}

		const std::size_t day_start = 0;
		const std::size_t day_len = first_hyphen_pos - day_start;
		const std::string_view day_sv = sv.substr(day_start, day_len);
		if (!isDay(day_sv))
		{
			logger::error("Malformed day: ", day_sv);
			return false;
		}

		const std::size_t month_start = first_hyphen_pos + 1;
		const std::size_t month_len = second_hyphen_pos - month_start;
		const std::string_view month_sv = sv.substr(month_start, month_len);
		if (!isMonth(month_sv))
		{
			logger::error("Malformed month: ", month_sv);
			return false;
		}

		const std::size_t short_year_start = second_hyphen_pos + 1;
		const std::size_t short_year_len = sv.length() - short_year_start;
		if (short_year_len != 2)
		{
			logger::error("Short year must be 2 digits, got length ", short_year_len);
			return false;
		}
		const unsigned char chr0 = static_cast<unsigned char>(day_sv[0]);
		const unsigned char chr1 = static_cast<unsigned char>(day_sv[1]);
		if (!(isDIGIT(chr0) && isDIGIT(chr1)))
		{
			logger::error("Invalid digit in short year");
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `day-name-l = %s"Monday" / %s"Tuesday" / %s"Wednesday" / %s"Thursday" / %s"Friday" / %s"Saturday" /
	 * %s"Sunday"`
	 */
	bool isDayNameL(std::string_view sv) noexcept
	{
		return sv == "Monday" || sv == "Tuesday" || sv == "Wednesday" || sv == "Thursday" || sv == "Friday"
			|| sv == "Saturday" || sv == "Sunday";
	}

	/**
	 * ABNF: `date3 = month SP ( 2DIGIT / ( SP 1DIGIT ))`
	 */
	bool isDate3(std::string_view sv) noexcept
	{
		const std::size_t space_pos = sv.find(' ');
		if (space_pos == std::string_view::npos)
		{
			logger::error("Missing SP");
			return false;
		}

		const std::size_t month_start = 0;
		const std::size_t month_len = space_pos - month_start;
		const std::string_view month_sv = sv.substr(month_start, month_len);
		if (!isMonth(month_sv))
		{
			logger::error("Malformed month: ", month_sv);
			return false;
		}

		const std::size_t day_start = space_pos + 1;
		const std::size_t day_len = sv.length() - day_start;
		if (day_len != 2)
		{
			logger::error("Day must be 2 characters, got length ", day_len);
			return false;
		}
		const std::string_view day_sv = sv.substr(day_start, day_len);
		const unsigned char chr0 = static_cast<unsigned char>(day_sv[0]);
		const unsigned char chr1 = static_cast<unsigned char>(day_sv[1]);
		if (!((isSP(chr0) || isDIGIT(chr0)) && isDIGIT(chr1)))
		{
			logger::error("Invalid day format: ", day_sv);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `query = *( pchar / "/" / "?" )`
	 */
	bool isQuery(std::string_view sv) noexcept
	{
		for (std::size_t idx = 0; idx < sv.length(); idx += 1)
		{
			if (idx + 2 < sv.length() && isPctEncoded(sv.substr(idx)))
			{
				idx += 3;
				continue;
			}
			unsigned char chr = static_cast<unsigned char>(sv[idx]);
			if (isPcharChar(chr) || chr == '/' || chr == '?')
			{
				idx += 1;
				continue;
			}

			logger::error("Invalid character at position ", idx, ": ", chr);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `fragment = *( pchar / "/" / "?" )`
	 */
	bool isFragment(std::string_view sv) noexcept
	{
		return isQuery(sv);
	}

	/**
	 * ABNF: `segment = *pchar`
	 */
	bool isSegment(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		for (std::size_t idx = 0; idx < sv.length(); idx += 1)
		{
			const unsigned char uchr = static_cast<unsigned char>(sv[idx]);
			if (uchr == '%')
			{
				const std::size_t pct_start = idx;
				constexpr std::size_t pct_len = 3;
				std::string_view pct_sv = sv.substr(pct_start, pct_len);
				if (!isPctEncoded(pct_sv))
				{
					logger::error("Malformed pct-encoded sequence at position ", idx);
					return false;
				}

				idx += 3;
			}
			else
			{
				if (!isPcharChar(uchr))
				{
					logger::error("Invalid pchar character: ", uchr);
					return false;
				}

				idx += 1;
			}
		}

		return true;
	}

	/**
	 * ABNF: `pchar = unreserved / pct-encoded / sub-delims / ":" / "@"`
	 */
	bool isPchar(std::string_view sv) noexcept
	{
		if (sv.length() != 3 && isPctEncoded(sv)) return true;

		return isPcharChar(static_cast<unsigned char>(sv.front()));
	}

	/**
	 * Does not check pct-encoded as that requires multiple characters.
	 */
	bool isPcharChar(unsigned char chr) noexcept
	{
		return isUnreserved(chr) || isSubDelims(chr) || chr == ':' || chr == '@';
	}

	/**
	 * ABNF: `pct-encoded = "%" HEXDIG HEXDIG`
	 */
	bool isPctEncoded(std::string_view sv) noexcept
	{
		if (sv.length() != 3)
		{
			logger::error("Expected 3 characters, got length ", sv.length());
			return false;
		}

		const unsigned char chr0 = static_cast<unsigned char>(sv[0]);
		const unsigned char chr1 = static_cast<unsigned char>(sv[1]);
		const unsigned char chr2 = static_cast<unsigned char>(sv[2]);
		if (!(chr0 == '%' && isHEXDIG(chr1) && isHEXDIG(chr2)))
		{
			logger::error("Invalid sequence: ", sv);
			return false;
		}
		return true;
	}

	/**
	 * ABNF: `chunked-body = *chunk last-chunk trailer-section CRLF`
	 */
	bool isChunkedBody(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		std::size_t idx = 0;
		const std::size_t len = sv.length();

		while (true)
		{
			if (static_cast<unsigned char>(sv.substr(idx, len - idx).empty()))
			{
				logger::error("Unexpected end of input");
				return false;
			}
			if (!isHEXDIG(static_cast<unsigned char>(sv[idx])))
			{
				logger::error("Expected HEXDIG at position ", idx);
				return false;
			}

			const std::size_t chunk_start = idx;

			while (idx < len && isHEXDIG(static_cast<unsigned char>(sv[idx]))) idx += 1;

			const std::size_t chunk_size_len = idx - chunk_start;
			const std::string_view chunk_size = sv.substr(chunk_start, chunk_size_len);
			auto chunk_size_dec = hexToDec(chunk_size);
			if (!chunk_size_dec)
			{
				logger::error("Failed to parse chunk-size: ", chunk_size);
				return false;
			}

			const std::size_t crlf_pos = sv.find("\r\n", idx);
			if (crlf_pos == std::string_view::npos)
			{
				logger::error("Missing CRLF after chunk-size");
				return false;
			}

			if (chunk_size_dec.value() == 0)
			{
				const std::size_t last_chunk_len = crlf_pos + CRLF_LEN - chunk_start;
				const std::string_view last_chunk = sv.substr(chunk_start, last_chunk_len);
				if (!isLastChunk(last_chunk))
				{
					logger::error("Malformed last-chunk");
					return false;
				}

				const std::string_view last_crlf = sv.substr(len - CRLF_LEN);
				if (!isCRLF(last_crlf))
				{
					logger::error("Missing trailing CRLF");
					return false;
				}

				const std::size_t trailer_section_start = chunk_start + last_chunk_len;
				const std::size_t trailer_section_len = len - CRLF_LEN - trailer_section_start;
				const std::string_view trailer_section = sv.substr(trailer_section_start, trailer_section_len);
				if (!isTrailerSection(trailer_section))
				{
					logger::error("Malformed trailer-section");
					return false;
				}

				break;
			}
			else
			{
				const std::size_t chunk_len = crlf_pos + CRLF_LEN + chunk_size_dec.value() + CRLF_LEN - chunk_start;
				const std::string_view chunk = sv.substr(chunk_start, chunk_len);
				if (!isChunk(chunk))
				{
					logger::error("Malformed chunk at position ", chunk_start);
					return false;
				}
				idx = chunk_start + chunk_len;
			}
		}
		return true;
	}

	/**
	 * ABNF: `chunk = chunk-size [ chunk-ext ] CRLF chunk-data CRLF`
	 */
	bool isChunk(std::string_view sv) noexcept
	{
		if (!isHEXDIG(static_cast<unsigned char>(sv.front())))
		{
			logger::error("Does not start with HEXDIG");
			return false;
		}

		std::size_t idx = 1;
		while (isHEXDIG(static_cast<unsigned char>(sv[idx]))) idx += 1;

		const std::string_view chunk_size = sv.substr(0, idx);
		auto chunk_size_dec = hexToDec(chunk_size);
		if (!chunk_size_dec)
		{
			logger::error("Failed to parse chunk-size: ", chunk_size);
			return false;
		}

		const std::size_t crlf_pos = sv.find("\r\n", idx);
		if (crlf_pos == std::string_view::npos)
		{
			logger::error("Missing CRLF after chunk-size/ext");
			return false;
		}

		const std::size_t chunk_ext_start = idx;
		const std::size_t chunk_ext_len = crlf_pos - idx;
		const std::string_view chunk_ext = sv.substr(chunk_ext_start, chunk_ext_len);
		if (!isChunkExt(chunk_ext))
		{
			logger::error("Malformed chunk-ext: ", chunk_ext);
			return false;
		}

		const std::size_t chunk_data_start = crlf_pos + CRLF_LEN;
		const std::size_t chunk_data_len = chunk_size_dec.value();
		const std::string_view chunk_data = sv.substr(chunk_data_start, chunk_data_len);
		if (chunk_data.length() != chunk_size_dec.value())
		{
			logger::error(
				"Chunk-data length mismatch: expected ", chunk_size_dec.value(), ", got ", chunk_data.length());
			return false;
		}
		for (const char chr : chunk_data)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isOCTET(uchr))
			{
				logger::error("Invalid octet in chunk-data: ", uchr);
				return false;
			}
		}

		const std::string_view crlf = sv.substr(chunk_data_start + chunk_data_len, CRLF_LEN);
		if (!isCRLF(crlf))
		{
			logger::error("Missing CRLF after chunk-data");
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `chunk-size = 1*HEXDIG`
	 */
	bool isChunkSize(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isHEXDIG(uchr))
			{
				logger::error("Invalid HEXDIG character: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `chunk-data = 1*OCTET`
	 */
	bool isChunkData(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isOCTET(uchr))
			{
				logger::error("Invalid octet: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `last-chunk = 1*"0" [ chunk-ext ] CRLF`
	 */
	bool isLastChunk(std::string_view sv) noexcept
	{
		if (sv.front() != '0')
		{
			logger::error("Does not start with '0'");
			return false;
		}

		std::size_t idx = 1;
		while (static_cast<unsigned char>(sv[idx]) == '0') idx += 1;

		const std::size_t chunk_ext_start = idx;
		std::size_t chunk_ext_len = sv.find_last_of("\r\n");
		if (chunk_ext_len == std::string_view::npos)
		{
			logger::error("Missing CRLF");
			return false;
		}
		chunk_ext_len -= chunk_ext_start + 1;
		const std::string_view chunk_ext = sv.substr(chunk_ext_start, chunk_ext_len);
		if (!isChunkExt(chunk_ext))
		{
			logger::error("Malformed chunk-ext: ", chunk_ext);
			return false;
		}

		return true;
	}

	/**
	 * ABNF: `chunk-ext = *( BWS ";" BWS chunk-ext-name [ BWS "=" BWS chunk-ext-val ] )`
	 */
	bool isChunkExt(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		std::size_t idx = 0;
		const std::size_t len = sv.length();
		while (idx < len)
		{
			idx = skipBWS(sv, idx);
			if (idx == len) return true;

			if (static_cast<unsigned char>(sv[idx]) != ';')
			{
				logger::error("Expected ';' at position ", idx);
				return false;
			}
			idx += 1;

			idx = skipBWS(sv, idx);
			if (idx == len)
			{
				logger::error("Missing chunk-ext-name after ';'");
				return false;
			}

			const std::size_t name_ext_start = idx;
			while (idx < len && isTChar(static_cast<unsigned char>(sv[idx])))
			{
				idx += 1;
			}
			if (idx == name_ext_start)
			{
				logger::error("Empty chunk-ext-name");
				return false;
			}
			if (idx == len) return true;

			idx = skipBWS(sv, idx);

			unsigned char chr = static_cast<unsigned char>(sv[idx]);

			if (chr != '=') continue;

			idx += 1;
			idx = skipBWS(sv, idx);
			if (idx == len)
			{
				logger::error("Missing chunk-ext-val after '='");
				return false;
			}

			const std::size_t val_ext_start = idx;
			std::size_t val_ext_len;
			chr = static_cast<unsigned char>(sv[idx]);
			if (isDQUOTE(chr))
			{
				std::size_t closed_quote_pos = val_ext_start + 1;
				while (closed_quote_pos < len)
				{
					const unsigned char quoted_chr = static_cast<unsigned char>(sv[closed_quote_pos]);
					const unsigned char prev_chr = static_cast<unsigned char>(sv[closed_quote_pos - 1]);
					if (isDQUOTE(quoted_chr) && prev_chr != '\\')
					{
						val_ext_len = closed_quote_pos - val_ext_start + 1;
						break;
					}
					closed_quote_pos += 1;
				}
				if (closed_quote_pos == len)
				{
					logger::error("Unterminated quoted-string in chunk-ext-val");
					return false;
				}
			}
			else
			{
				const std::size_t semicolon_pos = sv.find(';', val_ext_start);
				if (semicolon_pos == std::string_view::npos)
				{
					val_ext_len = len - val_ext_start;
				}
				else
				{
					val_ext_len = semicolon_pos - val_ext_start;
				}
			}
			const std::string_view val_ext = sv.substr(val_ext_start, val_ext_len);
			const std::string_view val_ext_trimmed = ft::trim(val_ext, " \t");
			if (!isChunkExtVal(val_ext_trimmed))
			{
				logger::error("Malformed chunk-ext-val: ", val_ext_trimmed);
				return false;
			}
			idx += val_ext_len;
		}
		return true;
	}

	/**
	 * ABNF: `chunk-ext-name = token`
	 */
	bool isChunkExtName(std::string_view sv) noexcept
	{
		return isToken(sv);
	}

	/**
	 * ABNF: `chunk-ext-val = token / quoted-string`
	 */
	bool isChunkExtVal(std::string_view sv) noexcept
	{
		return isToken(sv) || isQuotedString(sv);
	}

	/**
	 * ABNF: `trailer-section = *( field-line CRLF )`
	 */
	bool isTrailerSection(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		std::size_t idx = 0;
		const std::size_t len = sv.length();
		while (idx < len)
		{
			const std::size_t crlf_pos = sv.find("\r\n", idx);
			if (crlf_pos == std::string_view::npos)
			{
				logger::error("Missing CRLF after field-line");
				return false;
			}

			const std::size_t field_line_start = idx;
			const std::size_t field_line_len = crlf_pos - idx;
			const std::string_view field_line = sv.substr(field_line_start, field_line_len);
			if (!isFieldLine(field_line))
			{
				logger::error("Malformed field-line: ", field_line);
				return false;
			}

			idx += field_line_len + CRLF_LEN;
		}

		return true;
	}

	bool isContentLength(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isDIGIT(uchr))
			{
				logger::error("Invalid digit character: ", uchr);
				return false;
			}
		}

		return true;
	}

	/**
	 * ABNF: `quoted-string = DQUOTE *( qdtext / quoted-pair ) DQUOTE`
	 */
	bool isQuotedString(std::string_view sv) noexcept
	{
		if (sv.length() < 2)
		{
			logger::error("Too short");
			return false;
		}

		const unsigned char chr_front = static_cast<unsigned char>(sv.front());
		const unsigned char chr_back = static_cast<unsigned char>(sv.back());
		if (!(isDQUOTE(chr_front) && isDQUOTE(chr_back)))
		{
			logger::error("Not wrapped in DQUOTE");
			return false;
		}

		const std::string_view quoted_str = sv.substr(1, sv.length() - 2);
		std::size_t idx = 0;
		const std::size_t len = quoted_str.length();
		while (idx < len)
		{
			const unsigned char chr = static_cast<unsigned char>(quoted_str[idx]);

			if (chr == '\\')
			{
				if (idx + 1 >= len)
				{
					logger::error("Incomplete quoted-pair at end");
					return false;
				}

				const unsigned char escaped_chr = static_cast<unsigned char>(quoted_str[idx + 1]);
				if (!(isHTAB(escaped_chr) || isSP(escaped_chr) || isVCHAR(escaped_chr) || isOBSText(escaped_chr)))
				{
					logger::error("Invalid quoted-pair escape character: ", escaped_chr);
					return false;
				}
				idx += 2;
			}
			else
			{
				if (!isQDText(chr))
				{
					logger::error("Invalid qdtext character: ", chr);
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
	bool isQuotedPair(std::string_view sv) noexcept
	{
		if (sv.length() < 2)
		{
			logger::error("Too short");
			return false;
		}

		const unsigned char chr0 = static_cast<unsigned char>(sv[0]);
		const unsigned char chr1 = static_cast<unsigned char>(sv[1]);
		if (!(chr0 == '\\' && (isHTAB(chr1) || isSP(chr1) || isVCHAR(chr1) || isOBSText(chr1))))
		{
			logger::error("Invalid sequence");
			return false;
		}
		return true;
	}

	/**
	 * ABNF: `qdtext = HTAB / SP / %x21 / %x23-5B / %x5D-7E / obs-text`
	 */
	bool isQDText(unsigned char chr) noexcept
	{
		return isHTAB(chr) || isSP(chr) || chr == 0x21 || (chr >= 0x23 && chr <= 0x5B) || (chr >= 0x5D && chr <= 0x7E)
			|| isOBSText(chr);
	}

	/**
	 * ABNF: `token = 1*tchar`
	 */
	bool isToken(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!isTChar(uchr))
			{
				logger::error("Invalid tchar: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `tchar = "!" / "#" / "$" / "%" / "&" / "'" / "*" / "+" / "-" / "." / "^" / "_" / "``" / "|" / "~" / DIGIT /
	 * ALPHA`
	 */
	bool isTChar(unsigned char chr) noexcept
	{
		return chr == '!' || chr == '#' || chr == '$' || chr == '%' || chr == '&' || chr == '\'' || chr == '*'
			|| chr == '+' || chr == '-' || chr == '.' || chr == '^' || chr == '_' || chr == '`' || chr == '|'
			|| chr == '~' || chr == '#' || isALPHA(chr) || isDIGIT(chr);
	}

	/**
	 * ABNF: `OWS = *( SP / HTAB )`
	 */
	bool isOWS(std::string_view sv) noexcept
	{
		if (sv.empty()) return true;

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!(isHTAB(uchr) || isSP(uchr)))
			{
				logger::error("Invalid character: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `RWS = 1*( SP / HTAB )`
	 */
	bool isRWS(std::string_view sv) noexcept
	{
		if (sv.empty())
		{
			logger::error("Empty");
			return false;
		}

		for (const char chr : sv)
		{
			const unsigned char uchr = static_cast<unsigned char>(chr);
			if (!(isHTAB(uchr) || isSP(uchr)))
			{
				logger::error("Invalid character: ", uchr);
				return false;
			}
		}
		return true;
	}

	/**
	 * ABNF: `BWS = OWS`
	 */
	bool isBWS(std::string_view sv) noexcept
	{
		return isOWS(sv);
	}

	/**
	 * ABNF: `ALPHA = %x41-5A / %x61-7A`
	 */
	bool isALPHA(unsigned char chr) noexcept
	{
		return (chr >= 0x41 && chr <= 0x5A) || (chr >= 0x61 && chr <= 0x7A);
	}

	/**
	 * ABNF: `CR = %x0D`
	 */
	bool isCR(unsigned char chr) noexcept
	{
		return chr == 0x0D;
	}

	/**
	 * ABNF: `CRLF = CR LF`
	 */
	bool isCRLF(std::string_view sv) noexcept
	{
		return sv == "\r\n";
	}

	/**
	 * ABNF: `DIGIT = %x30-39`
	 */
	bool isDIGIT(unsigned char chr) noexcept
	{
		return chr >= 0x30 && chr <= 0x39;
	}

	/**
	 * ABNF: `DQUOTE = %x22`
	 */
	bool isDQUOTE(unsigned char chr) noexcept
	{
		return chr == 0x22;
	}

	/**
	 * According to RFC 5234 only uppercase is allowed, however RFC 9110 and RFC 9112 allow case-insensitivity.
	 *
	 * ABNF: `HEXDIG = DIGIT / "A" / "B" / "C" / "D" / "E" / "F"`
	 */
	bool isHEXDIG(unsigned char chr) noexcept
	{
		return isDIGIT(chr) || (chr >= 'A' && chr <= 'F') || (chr >= 'a' && chr <= 'f');
	}

	/**
	 * ABNF: `HTAB = %x09`
	 */
	bool isHTAB(unsigned char chr) noexcept
	{
		return chr == 0x09;
	}

	/**
	 * ABNF: `LF = %x0A`
	 */
	bool isLF(unsigned char chr) noexcept
	{
		return chr == 0x0A;
	}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

	/**
	 * ABNF: `OCTET = %x00-%xFF`
	 */
	bool isOCTET(unsigned char chr) noexcept
	{
		return chr >= 0x00 && chr <= 0xFF;
	}

#pragma GCC diagnostic pop

	/**
	 * ABNF: `SP = %x20`
	 */
	bool isSP(unsigned char chr) noexcept
	{
		return chr == 0x20;
	}

	/**
	 * ABNF: `VCHAR = %x21-7E`
	 */
	bool isVCHAR(unsigned char chr) noexcept
	{
		return chr >= 0x21 && chr <= 0x7E;
	}

	/**
	 * ABNF: `WSP = SP / HTAB`
	 */
	bool isWSP(unsigned char chr) noexcept
	{
		return isSP(chr) || isHTAB(chr);
	}

	/**
	 * ABNF: `unreserved = ALPHA / DIGIT / "-" / "." / "_" / "~"`
	 */
	bool isUnreserved(unsigned char chr) noexcept
	{
		return isALPHA(chr) || isDIGIT(chr) || chr == '-' || chr == '.' || chr == '_' || chr == '~';
	}

	/**
	 * ABNF: `reserved = gen-delims / sub-delims`
	 */
	bool isReserved(unsigned char chr) noexcept
	{
		return isGenDelims(chr) || isSubDelims(chr);
	}

	/**
	 * ABNF: `gen-delims = ":" / "/" / "?" / "#" / "[" / "]" / "@"`
	 */
	bool isGenDelims(unsigned char chr) noexcept
	{
		return chr == ':' || chr == '/' || chr == '?' || chr == '#' || chr == '[' || chr == ']' || chr == '@';
	}

	/**
	 * ABNF: `sub-delims = "!" / "$" / "&" / "'" / "(" / ")" / "*" / "+" / "," / ";" / "="`
	 */
	bool isSubDelims(unsigned char chr) noexcept
	{
		return chr == '!' || chr == '$' || chr == '&' || chr == '\'' || chr == '(' || chr == ')' || chr == '*'
			|| chr == '+' || chr == ',' || chr == ';' || chr == '=';
	}

} // namespace HTTPRules