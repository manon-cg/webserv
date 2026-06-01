#ifndef ENUM_UTILS_HPP
#define ENUM_UTILS_HPP

#include <string>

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
	TRACE,   // unused
	PATCH,   // unused
};

enum class EHTTPStatusCode
{
	OK = 200,
	CREATED = 201,
	NO_CONTENT = 204,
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
	REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
	INTERNAL_SERVER_ERROR = 500,
	NOT_IMPLEMENTED = 501,
	HTTP_VERSION_NOT_SUPPORTED = 505,
};

enum class EMessageBody
{
	NONE,
	CONTENT_LENGTH,
	CHUNKED,
};

enum class EReturnValues
{
	SUCCESS,
	FAILURE_NONFATAL,
	FAILURE_FATAL
};

enum class EServerDirectives
{
	ALLOW_METHODS,
	AUTOINDEX,
	CLIENT_MAX_BODY_SIZE,
	ERROR_PAGE,
	HOSTNAME,
	INDEX,
	LISTEN,
	ROOT,
	UPLOAD_PATH,
	ESERVERDIRECTIVES_SIZE
};

enum class ELocationDirectives
{
	ALLOW_METHODS,
	AUTOINDEX,
	CGI_TYPES,
	CLIENT_MAX_BODY_SIZE,
	ERROR_PAGE,
	INDEX,
	RETURN,
	ROOT,
	UPLOAD_PATH,
	ELOCATIONDIRECTIVES_SIZE
};

// random code to string stuff
const std::string toString(EHTTPStatusCode code) noexcept;
const std::string toString(EMethod code) noexcept;

// code to int
int toInt(EHTTPStatusCode code) noexcept;

#endif /* ENUM_UTILS_HPP */