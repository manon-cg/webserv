#ifndef ENUM_UTILS_HPP
#define ENUM_UTILS_HPP

#include <string>

// enum class
enum class ERequestStatus
{
	DEFAULT,
	COMPLETE, // will be replaced
	INCOMPLETE, // will be replaced
	CHUNKED, // deprecated
	TIMEOUT,
	BAD_REQUEST,
};

enum class EPlaceholder
{
	PENDING,
	HEADER_RECEIVED,
	BODY_RECEIVED,
	ERROR,
};

enum class EMethod
{
	GET,
	HEAD, // unused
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
	MOVED_PERMANENTLY = 301,
	FOUND = 302,
	TEMPORARY_REDIRECT = 307,
	PERMANENT_REDIRECT = 308,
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

// functions for turning enums to string or ints to enums
std::string		toString(EHTTPStatusCode code) noexcept;
std::string		toString(EMethod code) noexcept;
std::string		toString(ERequestStatus code) noexcept;
EHTTPStatusCode	toStatusCode(int number) noexcept;

#endif /* ENUM_UTILS_HPP */