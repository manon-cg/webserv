#ifndef HTTPRULES_HPP
# define HTTPRULES_HPP

# include <string_view>
# include <expected>
# include <optional>

enum class EMethod
{
	GET,
	HEAD,
	POST,
	PUT, // unused
	DELETE,
	CONNECT, // unused
	OPTIONS, // unused
	TRACE, // unused
};

enum class EHTTPStatusCode
{
	OK = 200,
	CREATED = 201,
	BAD_REQUEST = 400,
	UNAUTHORIZED = 401,
	FORBIDDEN = 403,
	NOT_FOUND = 404,
	METHOD_NOT_ALLOWED = 405,
	REQUEST_TIMEOUT = 408,
	CONTENT_TOO_LARGE = 413,
	URI_TOO_LONG = 414,
	UNSUPPORTED_MEDIA_TYPE = 415,
	IM_A_TEAPOT = 418,
	INTERNAL_SERVER_ERROR = 500,
	NOT_IMPLEMENTED = 501,
	HTTP_VERSION_NOT_SUPPORTED = 505,
};

enum class ERequestStatus
{
	COMPLETE,
	INCOMPLETE,
};

enum class ECheckpoint
{
	START_LINE,
	FIELD_LINE,
	MESSAGE_BODY,
};

constexpr std::string_view toStringView(EHTTPStatusCode code) noexcept;

/**
 * TODO:
 * - Change `bool` return to `std::expected<bool, EHTTPStatusCode>`
 * - Reason: We need to be able to differentiate between "lacking data" and "malformed data".
 * If data is lacking, `false` can be returned. Otherwise a status code gets returned to
 * specify what error ocurred. `true` is when the message request has been completed.
 */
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
		static bool isStatusLine(std::string_view strv) noexcept;
		static bool isStatusCode(std::string_view strv) noexcept;
		static bool isReasonPhrase(std::string_view strv) noexcept;

		// HTTP Version (RFC 9112)
		static bool isHTTPVersion(std::string_view strv) noexcept;
		static bool isHTTPName(std::string_view strv) noexcept;

		// Header Fields (RFC 9112)
		static bool isFieldLine(std::string_view strv) noexcept;
		static bool isFieldName(std::string_view strv) noexcept;
		static bool isFieldValue(std::string_view strv) noexcept;
		static bool isFieldContent(std::string_view strv) noexcept;
		static bool isFieldVChar(unsigned char chr) noexcept;
		static bool isOBSText(unsigned char chr) noexcept; // OBS - Obsolete

		// URI Components (RFC 3986)
		static bool isQuery(std::string_view strv) noexcept;
		static bool isFragment(std::string_view strv) noexcept;
		static bool isSegment(std::string_view strv) noexcept;
		static bool isPchar(std::string_view strv) noexcept;
		static bool isPctEncoded(std::string_view strv) noexcept;

		// Chunked Transfer Encoding (RFC 9112)
		static bool isChunkedBody(std::string_view strv) noexcept;
		static bool isChunk(std::string_view strv) noexcept;
		static bool isChunkSize(std::string_view strv) noexcept;
		static bool isChunkData(std::string_view strv) noexcept;
		static bool isLastChunk(std::string_view strv) noexcept;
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

