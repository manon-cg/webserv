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
	// // 1xx Informational response
	// CONTINUE = 100,
	// SWITCHING_PROTOCOLS = 101,
	// PROCESSING = 102,
	// EARLY_HINTS = 103,

	// 2xx Success
	OK = 200,
	CREATED = 201,
	// ACCEPTED = 202,
	// NON_AUTHORITATIVE_INFORMATION = 203,
	// NO_CONTENT = 204,
	// RESET_CONTENT = 205,
	// PARTIAL_CONTENT = 206,
	// MULTI_STATUS = 207,
	// ALREADY_REPORTED = 208,
	// IM_USED = 226,

	// 3xx Redirection
	// MULTIPLE_CHOICES = 300,
	// MOVED_PERMANENTLY = 301,
	// FOUND = 302,
	// SEE_OTHER = 303,
	// NOT_MODIFIED = 304,
	// USE_PROXY = 305,
	// TEMPORARY_REDIRECT = 307,
	// PERMANENT_REDIRECT = 308,

	// 4xx Client Error
	BAD_REQUEST = 400,
	UNAUTHORIZED = 401,
	FORBIDDEN = 403,
	NOT_FOUND = 404,
	METHOD_NOT_ALLOWED = 405,
	// NOT_ACCEPTABLE = 406,
	// PROXY_AUTHENTICATION_REQUIRED = 407,
	REQUEST_TIMEOUT = 408,
	// CONFLICT = 409,
	// GONE = 410,
	// LENGTH_REQUIRED = 411,
	// PRECONDITION_FAILED = 412,
	CONTENT_TOO_LARGE = 413,
	URI_TOO_LONG = 414,
	UNSUPPORTED_MEDIA_TYPE = 415,
	// RANGE_NOT_SATISFIABLE = 416,
	// EXPECTATION_FAILED = 417,
	IM_A_TEAPOT = 418,
	// MISDIRECTED_REQUEST = 421,
	// UNPROCESSABLE_CONTENT = 422,
	// LOCKED = 423,
	// FAILED_DEPENDENCY = 424,
	// TOO_EARLY = 425,
	// UPGRADE_REQUIRED = 426,
	// PRECONDITION_REQUIRED = 428,
	// TOO_MANY_REQUESTS = 429,
	// REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
	// UNAVAILABLE_FOR_LEGAL_REASONS = 451,

	// 5xx Server Error
	INTERNAL_SERVER_ERROR = 500,
	NOT_IMPLEMENTED = 501,
	// BAD_GATEWAY = 502,
	// SERVICE_UNAVAILABLE = 503,
	// GATEWAY_TIMEOUT = 504,
	HTTP_VERSION_NOT_SUPPORTED = 505,
	// VARIANT_ALSO_NEGOTIATES = 506,
	// INSUFFICIENT_STORAGE = 507,
	// LOOP_DETECTED = 508,
	// NOT_EXTENDED = 510,
	// NETWORK_AUTHENTICATION_FAILED = 511,
};

constexpr std::string_view toStringView(EHTTPStatusCode code) noexcept;

class HTTPRules
{
	protected:
		static constexpr std::size_t CRLF_LEN = 2;

		// HTTP Message (RFC 9112)
		static bool isHTTPMessage(std::string_view strv) noexcept;
		static bool isStartLine(std::string_view strv) noexcept;
		static bool isMessageBody(std::string_view strv) noexcept;

		// Request Line (RFC 9112)
		static bool isRequestLine(std::string_view strv) noexcept;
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

