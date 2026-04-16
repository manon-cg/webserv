#ifndef ENUM_UTILS_HPP
# define ENUM_UTILS_HPP

# include <string_view>

// enum class
enum class ERequestStatus
{
	COMPLETE,
	INCOMPLETE,
	TIMEOUT,
};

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

enum class ECheckpoint
{
	START_LINE,
	FIELD_LINE,
	MESSAGE_BODY,
};

// random code to string stuff
constexpr std::string_view toStringView(EHTTPStatusCode code) noexcept;

#endif /* ENUM_UTILS_HPP */