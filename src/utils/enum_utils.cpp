#include "enum_utils.hpp"
#include "logger.hpp"

std::string toString(EHTTPStatusCode code) noexcept
{
	using namespace std::string_literals;

	switch (code)
	{
		case EHTTPStatusCode::OK: return "200 OK"s;
		case EHTTPStatusCode::CREATED: return "201 Created"s;
		case EHTTPStatusCode::NO_CONTENT: return "204 No Content"s;
		case EHTTPStatusCode::MOVED_PERMANENTLY: return "301 Moved Permanently"s;
		case EHTTPStatusCode::FOUND: return "302 Found"s;
		case EHTTPStatusCode::TEMPORARY_REDIRECT: return "307 Temporary Redirect"s;
		case EHTTPStatusCode::PERMANENT_REDIRECT: return "308 Permanent Redirect"s;
		case EHTTPStatusCode::BAD_REQUEST: return "400 Bad Request"s;
		case EHTTPStatusCode::UNAUTHORIZED: return "401 Unauthorized"s;
		case EHTTPStatusCode::FORBIDDEN: return "403 Forbidden"s;
		case EHTTPStatusCode::NOT_FOUND: return "404 Not Found"s;
		case EHTTPStatusCode::METHOD_NOT_ALLOWED: return "405 Method Not Allowed"s;
		case EHTTPStatusCode::REQUEST_TIMEOUT: return "408 Request Timeout"s;
		case EHTTPStatusCode::CONTENT_TOO_LARGE: return "413 Content Too Large"s;
		case EHTTPStatusCode::URI_TOO_LONG: return "414 URI Too Long"s;
		case EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE: return "415 Unsupported Media Type"s;
		case EHTTPStatusCode::IM_A_TEAPOT: return "418 I'm A Teapot"s;
		case EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE: return "431 Request Header Fields Too Large"s;
		case EHTTPStatusCode::INTERNAL_SERVER_ERROR: return "500 Internal Server Error"s;
		case EHTTPStatusCode::NOT_IMPLEMENTED: return "501 Not Implemented"s;
		case EHTTPStatusCode::BAD_GATEWAY: return "502 Bad Gateway"s;
		case EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED: return "505 HTTP Version Not Supported"s;
		default: break;
	}
	logger::error("Missing status code string");
	return "Missing status code string"s;
}

std::string toString(EMethod code) noexcept
{
	using namespace std::string_literals;

	switch (code)
	{
		case EMethod::GET: return "GET"s;
		case EMethod::HEAD: return "HEAD"s;
		case EMethod::POST: return "POST"s;
		case EMethod::PUT: return "PUT"s; // unused
		case EMethod::DELETE: return "DELETE"s;
		case EMethod::CONNECT: return "CONNECT"s; // unused
		case EMethod::OPTIONS: return "OPTIONS"s; // unused
		case EMethod::TRACE: return "TRACE"s;     // unused
		case EMethod::PATCH: return "PATCH"s;     // unused
		default: break;
	}
	logger::error("Missing Method String");
	return "Unknown Method"s;
}

// TODO: Remove/Replace this
std::string toString(ERequestStatus code) noexcept
{
	using namespace std::string_literals;

	switch (code)
	{
		case ERequestStatus::PENDING: return "PENDING"s;
		case ERequestStatus::RECEIVE_DEFAULT: return "RECEIVING_DEFAULT"s;
		case ERequestStatus::RECEIVE_CHUNKED: return "RECEIVING_CHUNKED"s;
		case ERequestStatus::RECEIVED: return "RECEIVED"s;
		case ERequestStatus::TIMEOUT: return "TIMEOUT"s;
		case ERequestStatus::FATAL: return "FATAL"s;
		default: break;
	}
	return "Unknown Request status"s;
}

EHTTPStatusCode toStatusCode(int number) noexcept
{
	using namespace std::string_literals;

	switch (number)
	{
		case 200: return EHTTPStatusCode::OK;
		case 201: return EHTTPStatusCode::CREATED;
		case 204: return EHTTPStatusCode::NO_CONTENT;
		case 301: return EHTTPStatusCode::MOVED_PERMANENTLY;
		case 302: return EHTTPStatusCode::FOUND;
		case 307: return EHTTPStatusCode::TEMPORARY_REDIRECT;
		case 308: return EHTTPStatusCode::PERMANENT_REDIRECT;
		case 400: return EHTTPStatusCode::BAD_REQUEST;
		case 401: return EHTTPStatusCode::UNAUTHORIZED;
		case 403: return EHTTPStatusCode::FORBIDDEN;
		case 404: return EHTTPStatusCode::NOT_FOUND;
		case 405: return EHTTPStatusCode::METHOD_NOT_ALLOWED;
		case 408: return EHTTPStatusCode::REQUEST_TIMEOUT;
		case 413: return EHTTPStatusCode::CONTENT_TOO_LARGE;
		case 414: return EHTTPStatusCode::URI_TOO_LONG;
		case 415: return EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE;
		case 418: return EHTTPStatusCode::IM_A_TEAPOT;
		case 431: return EHTTPStatusCode::REQUEST_HEADER_FIELDS_TOO_LARGE;
		case 500: return EHTTPStatusCode::INTERNAL_SERVER_ERROR;
		case 501: return EHTTPStatusCode::NOT_IMPLEMENTED;
		case 505: return EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED;
		default: break;
	}
	logger::error("Missing status code int");
	return EHTTPStatusCode::BAD_REQUEST;
}