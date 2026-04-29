#ifndef HTTPRULES_HPP
# define HTTPRULES_HPP

# include "enum_utils.hpp"
# include <string_view>
# include <expected>
# include <optional>

class HTTPRules
{
	protected:
		static constexpr std::size_t CRLF_LEN = 2;

		// HTTP Message (RFC 9112)
		static std::expected<bool, EHTTPStatusCode> isHTTPMessage(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isStartLine(std::string_view strv) noexcept;
		static bool isMessageBody(std::string_view strv) noexcept;

		// Request Line (RFC 9112)
		static std::expected<bool, EHTTPStatusCode> isRequestLine(std::string_view strv) noexcept;
		static bool isMethod(std::string_view strv) noexcept;
		static bool isRequestTarget(std::string_view strv) noexcept;
		static bool isOriginForm(std::string_view strv) noexcept;
		static bool isAbsolutePath(std::string_view strv) noexcept;

		// Status Line (RFC 9112)
		static std::expected<bool, EHTTPStatusCode> isStatusLine(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isStatusCode(std::string_view strv) noexcept;
		static bool isReasonPhrase(std::string_view strv) noexcept;

		// HTTP Version (RFC 9112)
		static bool isHTTPVersion(std::string_view strv) noexcept;
		static bool isHTTPName(std::string_view strv) noexcept;

		// Header Fields (RFC 9112)
		static std::expected<bool, EHTTPStatusCode> isFieldLine(std::string_view strv) noexcept;
		static bool isFieldName(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isFieldValue(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isFieldContent(std::string_view strv) noexcept;
		static bool isFieldVChar(unsigned char chr) noexcept;
		static bool isOBSText(unsigned char chr) noexcept; // OBS - Obsolete

		// CGI Response (RFC 3875)
		static bool isDocumentResponse(std::string_view strv) noexcept;
		static bool isStatus(std::string_view strv) noexcept;
		static bool isExtensionCode(std::string_view strv) noexcept;
		static bool isReasonPhraseCGI(std::string_view strv) noexcept;
		static bool isOtherField(std::string_view strv) noexcept;
		static bool isProtocolField(std::string_view strv) noexcept;
		static bool isExtensionField(std::string_view strv) noexcept;
		static bool isGenericField(std::string_view strv) noexcept;
		static bool isResponseBody(std::string_view strv) noexcept;
		static bool isTEXT(unsigned char chr) noexcept;

		// Content Type (RFC 9110)
		static bool isContentType(std::string_view strv) noexcept;
		static bool isMediaType(std::string_view strv) noexcept;
		static bool isType(std::string_view strv) noexcept;
		static bool isSubtype(std::string_view strv) noexcept;

		// Parameter (RFC 9110)
		static bool isParameters(std::string_view strv) noexcept;
		static bool isParameter(std::string_view strv) noexcept;
		static bool isParameterName(std::string_view strv) noexcept;
		static bool isParameterValue(std::string_view strv) noexcept;

		// Date/Time Formats (RFC 9110)
		static bool isHTTPDate(std::string_view strv) noexcept;
		static bool isIMFFixdate(std::string_view strv) noexcept;
		static bool isOBSDate(std::string_view strv) noexcept;
		static bool isDayName(std::string_view strv) noexcept;
		static bool isDate1(std::string_view strv) noexcept;
		static bool isDay(std::string_view strv) noexcept;
		static bool isMonth(std::string_view strv) noexcept;
		static bool isYear(std::string_view strv) noexcept;
		static bool isGMT(std::string_view strv) noexcept;
		static bool isTimeOfDay(std::string_view strv) noexcept;
		static bool isHour(std::string_view strv) noexcept;
		static bool isMinute(std::string_view strv) noexcept;
		static bool isSecond(std::string_view strv) noexcept;
		static bool isRfc850Date(std::string_view strv) noexcept;
		static bool isAsctimeDate(std::string_view strv) noexcept;
		static bool isDate2(std::string_view strv) noexcept;
		static bool isDayNameL(std::string_view strv) noexcept;
		static bool isDate3(std::string_view strv) noexcept;

		// URI Components (RFC 3986)
		static bool isQuery(std::string_view strv) noexcept;
		static bool isFragment(std::string_view strv) noexcept;
		static bool isSegment(std::string_view strv) noexcept;
		static bool isPchar(std::string_view strv) noexcept;
		static bool isPctEncoded(std::string_view strv) noexcept;

		// Chunked Transfer Encoding (RFC 9112)
		static std::expected<bool, EHTTPStatusCode> isChunkedBody(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isChunk(std::string_view strv) noexcept;
		static bool isChunkSize(std::string_view strv) noexcept;
		static bool isChunkData(std::string_view strv) noexcept;
		static std::expected<bool, EHTTPStatusCode> isLastChunk(std::string_view strv) noexcept;
		static bool isChunkExt(std::string_view strv) noexcept; // Ext - Extension
		static bool isChunkExtName(std::string_view strv) noexcept;
		static bool isChunkExtVal(std::string_view strv) noexcept;
		static bool isTrailerSection(std::string_view strv) noexcept;

		static bool isContentLength(std::string_view strv) noexcept;

		// Quoted Strings (RFC 9110)
		static bool isQuotedString(std::string_view strv) noexcept;
		static bool isQuotedPair(std::string_view strv) noexcept;
		static bool isQDText(unsigned char chr) noexcept; // QD - Quoted

		// Tokens (RFC 9110)
		static bool isToken(std::string_view strv) noexcept;
		static bool isTChar(unsigned char chr) noexcept;

		// Whitespace (RFC 9110)
		static bool isOWS(std::string_view strv) noexcept; // OWS - Optional White Space
		static bool isRWS(std::string_view strv) noexcept; // RWS - Required White Space
		static bool isBWS(std::string_view strv) noexcept; // BWS - Bad White Space

		// Core Rules (RFC 5234)
		static bool isALPHA(unsigned char chr) noexcept;
		static bool isCR(unsigned char chr) noexcept;
		static bool isCRLF(std::string_view strv) noexcept;
		static bool isDIGIT(unsigned char chr) noexcept;
		static bool isDQUOTE(unsigned char chr) noexcept;
		static bool isHEXDIG(unsigned char chr) noexcept;
		static bool isHTAB(unsigned char chr) noexcept;
		static bool isLF(unsigned char chr) noexcept;
		static bool isOCTET(unsigned char chr) noexcept;
		static bool isSP(unsigned char chr) noexcept;
		static bool isVCHAR(unsigned char chr) noexcept;
		static bool isWSP(unsigned char chr) noexcept;

		// URI Character Classes (RFC 3986)
		static bool isUnreserved(unsigned char chr) noexcept;
		static bool isReserved(unsigned char chr) noexcept;
		static bool isGenDelims(unsigned char chr) noexcept;
		static bool isSubDelims(unsigned char chr) noexcept;

		static std::string_view trim(std::string_view strv, std::string_view delimiters) noexcept;

	private:
		static bool isPcharChar(unsigned char chr) noexcept;
		static std::size_t skipBWS(std::string_view strv, std::size_t idx) noexcept;
		static std::optional<std::size_t> hexToDec(std::string_view strv) noexcept;
};

#endif /* HTTPRULES_HPP */

