#ifndef HTTPParser_HPP
# define HTTPParser_HPP

# include <HTTPRules.hpp>
# include <expected>
# include <iostream>
# include <vector>
# include <unordered_map>

constexpr std::size_t CRLF_LEN = 2;
constexpr std::size_t HEADER_BODY_SEP_LEN = 4;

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
    // 1xx Informational response
    CONTINUE = 100,
    SWITCHING_PROTOCOLS = 101,
    PROCESSING = 102,
    EARLY_HINTS = 103,

    // 2xx Success
    OK = 200,
    CREATED = 201,
    ACCEPTED = 202,
    NON_AUTHORITATIVE_INFORMATION = 203,
    NO_CONTENT = 204,
    RESET_CONTENT = 205,
    PARTIAL_CONTENT = 206,
    MULTI_STATUS = 207,
    ALREADY_REPORTED = 208,
    IM_USED = 226,

    // 3xx Redirection
    MULTIPLE_CHOICES = 300,
    MOVED_PERMANENTLY = 301,
    FOUND = 302,
    SEE_OTHER = 303,
    NOT_MODIFIED = 304,
    USE_PROXY = 305,
    TEMPORARY_REDIRECT = 307,
    PERMANENT_REDIRECT = 308,

    // 4xx Client Error
    BAD_REQUEST = 400,
    UNAUTHORIZED = 401,
    FORBIDDEN = 403,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
    NOT_ACCEPTABLE = 406,
    PROXY_AUTHENTICATION_REQUIRED = 407,
    REQUEST_TIMEOUT = 408,
    CONFLICT = 409,
    GONE = 410,
    LENGTH_REQUIRED = 411,
    PRECONDITION_FAILED = 412,
    CONTENT_TOO_LARGE = 413,
    URI_TOO_LONG = 414,
    UNSUPPORTED_MEDIA_TYPE = 415,
    RANGE_NOT_SATISFIABLE = 416,
    EXPECTATION_FAILED = 417,
    IM_A_TEAPOT = 418,
    MISDIRECTED_REQUEST = 421,
    UNPROCESSABLE_CONTENT = 422,
    LOCKED = 423,
    FAILED_DEPENDENCY = 424,
    TOO_EARLY = 425,
    UPGRADE_REQUIRED = 426,
    PRECONDITION_REQUIRED = 428,
    TOO_MANY_REQUESTS = 429,
    REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
    UNAVAILABLE_FOR_LEGAL_REASONS = 451,

    // 5xx Server Error
    INTERNAL_SERVER_ERROR = 500,
    NOT_IMPLEMENTED = 501,
    BAD_GATEWAY = 502,
    SERVICE_UNAVAILABLE = 503,
    GATEWAY_TIMEOUT = 504,
    HTTP_VERSION_NOT_SUPPORTED = 505,
    VARIANT_ALSO_NEGOTIATES = 506,
    INSUFFICIENT_STORAGE = 507,
    LOOP_DETECTED = 508,
    NOT_EXTENDED = 510,
    NETWORK_AUTHENTICATION_FAILED = 511,
};

class HTTPParser : public HTTPRules
{
	public:
		HTTPParser(std::string_view request);

		std::expected<bool, EHTTPStatusCode> parseRequestLine();
		void parseHeaders();
		void parseBody();

		std::string_view getResponse() const;
		std::string_view getRequestLine() const;
		EMethod getMethod() const;
		std::string_view getRequestTarget() const;
		std::string_view getHTTPVersion() const;

	private:
		std::string request_;
		std::string response_;

		std::string_view request_line_;
		EMethod e_method_;
		std::string_view request_target_;
		std::string_view http_version_;
		std::expected<bool, EHTTPStatusCode> extractRequestMethod();
		std::expected<bool, EHTTPStatusCode> extractRequestTarget();
		std::expected<bool, EHTTPStatusCode> extractHTTPVersion();

		std::string_view request_headers_;
		std::unordered_map<std::string_view, std::string_view> header_key_values_;

		std::string_view request_body_;


};

#endif /* HTTPParser_HPP */
