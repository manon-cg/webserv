#ifndef HTTPRULES_HPP
#define HTTPRULES_HPP

#include "enum_utils.hpp"
#include <expected>
#include <optional>
#include <string_view>

namespace HTTPRules
{
	constexpr std::size_t CRLF_LEN = 2;

	// HTTP Message (RFC 9112)
	std::expected<bool, EHTTPStatusCode> isHTTPMessage(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isStartLine(std::string_view sv) noexcept;
	bool isMessageBody(std::string_view sv) noexcept;

	// Request Line (RFC 9112)
	std::expected<bool, EHTTPStatusCode> isRequestLine(std::string_view sv) noexcept;
	bool isMethod(std::string_view sv) noexcept;
	bool isRequestTarget(std::string_view sv) noexcept;
	bool isOriginForm(std::string_view sv) noexcept;
	bool isAbsolutePath(std::string_view sv) noexcept;

	// Status Line (RFC 9112)
	std::expected<bool, EHTTPStatusCode> isStatusLine(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isStatusCode(std::string_view sv) noexcept;
	bool isReasonPhrase(std::string_view sv) noexcept;

	// HTTP Version (RFC 9112)
	bool isHTTPVersion(std::string_view sv) noexcept;
	bool isHTTPName(std::string_view sv) noexcept;

	// Header Fields (RFC 9112)
	std::expected<bool, EHTTPStatusCode> isFieldLine(std::string_view sv) noexcept;
	bool isFieldName(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isFieldValue(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isFieldContent(std::string_view sv) noexcept;
	bool isFieldVChar(unsigned char chr) noexcept;
	bool isOBSText(unsigned char chr) noexcept; // OBS - Obsolete

	// CGI Response (RFC 3875)
	bool isDocumentResponse(std::string_view sv) noexcept;
	bool isContentTypeCGI(std::string_view sv) noexcept;
	bool isStatus(std::string_view sv) noexcept;
	bool isExtensionCode(std::string_view sv) noexcept;
	bool isReasonPhraseCGI(std::string_view sv) noexcept;
	bool isOtherField(std::string_view sv) noexcept;
	bool isProtocolField(std::string_view sv) noexcept;
	bool isExtensionField(std::string_view sv) noexcept;
	bool isGenericField(std::string_view sv) noexcept;
	bool isResponseBody(std::string_view sv) noexcept;
	bool isTEXT(unsigned char chr) noexcept;

	// Content Type (RFC 9110)
	bool isContentType(std::string_view sv) noexcept;
	bool isMediaType(std::string_view sv) noexcept;
	bool isType(std::string_view sv) noexcept;
	bool isSubtype(std::string_view sv) noexcept;

	// Parameter (RFC 9110)
	bool isParameters(std::string_view sv) noexcept;
	bool isParameter(std::string_view sv) noexcept;
	bool isParameterName(std::string_view sv) noexcept;
	bool isParameterValue(std::string_view sv) noexcept;

	// Date/Time Formats (RFC 9110)
	bool isHTTPDate(std::string_view sv) noexcept;
	bool isIMFFixdate(std::string_view sv) noexcept;
	bool isOBSDate(std::string_view sv) noexcept;
	bool isDayName(std::string_view sv) noexcept;
	bool isDate1(std::string_view sv) noexcept;
	bool isDay(std::string_view sv) noexcept;
	bool isMonth(std::string_view sv) noexcept;
	bool isYear(std::string_view sv) noexcept;
	bool isGMT(std::string_view sv) noexcept;
	bool isTimeOfDay(std::string_view sv) noexcept;
	bool isHour(std::string_view sv) noexcept;
	bool isMinute(std::string_view sv) noexcept;
	bool isSecond(std::string_view sv) noexcept;
	bool isRfc850Date(std::string_view sv) noexcept;
	bool isAsctimeDate(std::string_view sv) noexcept;
	bool isDate2(std::string_view sv) noexcept;
	bool isDayNameL(std::string_view sv) noexcept;
	bool isDate3(std::string_view sv) noexcept;

	// URI Components (RFC 3986)
	bool isQuery(std::string_view sv) noexcept;
	bool isFragment(std::string_view sv) noexcept;
	bool isSegment(std::string_view sv) noexcept;
	bool isPchar(std::string_view sv) noexcept;
	bool isPctEncoded(std::string_view sv) noexcept;

	// Chunked Transfer Encoding (RFC 9112)
	std::expected<bool, EHTTPStatusCode> isChunkedBody(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isChunk(std::string_view sv) noexcept;
	bool isChunkSize(std::string_view sv) noexcept;
	bool isChunkData(std::string_view sv) noexcept;
	std::expected<bool, EHTTPStatusCode> isLastChunk(std::string_view sv) noexcept;
	bool isChunkExt(std::string_view sv) noexcept; // Ext - Extension
	bool isChunkExtName(std::string_view sv) noexcept;
	bool isChunkExtVal(std::string_view sv) noexcept;
	bool isTrailerSection(std::string_view sv) noexcept;

	bool isContentLength(std::string_view sv) noexcept;

	// Quoted Strings (RFC 9110)
	bool isQuotedString(std::string_view sv) noexcept;
	bool isQuotedPair(std::string_view sv) noexcept;
	bool isQDText(unsigned char chr) noexcept; // QD - Quoted

	// Tokens (RFC 9110)
	bool isToken(std::string_view sv) noexcept;
	bool isTChar(unsigned char chr) noexcept;

	// Whitespace (RFC 9110)
	bool isOWS(std::string_view sv) noexcept; // OWS - Optional White Space
	bool isRWS(std::string_view sv) noexcept; // RWS - Required White Space
	bool isBWS(std::string_view sv) noexcept; // BWS - Bad White Space

	// Core Rules (RFC 5234)
	bool isALPHA(unsigned char chr) noexcept;
	bool isCR(unsigned char chr) noexcept;
	bool isCRLF(std::string_view sv) noexcept;
	bool isDIGIT(unsigned char chr) noexcept;
	bool isDQUOTE(unsigned char chr) noexcept;
	bool isHEXDIG(unsigned char chr) noexcept;
	bool isHTAB(unsigned char chr) noexcept;
	bool isLF(unsigned char chr) noexcept;
	bool isOCTET(unsigned char chr) noexcept;
	bool isSP(unsigned char chr) noexcept;
	bool isVCHAR(unsigned char chr) noexcept;
	bool isWSP(unsigned char chr) noexcept;

	// URI Character Classes (RFC 3986)
	bool isUnreserved(unsigned char chr) noexcept;
	bool isReserved(unsigned char chr) noexcept;
	bool isGenDelims(unsigned char chr) noexcept;
	bool isSubDelims(unsigned char chr) noexcept;

	bool isPcharChar(unsigned char chr) noexcept;
}; // namespace HTTPRules

#endif /* HTTPRULES_HPP */
