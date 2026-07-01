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
		case EMethod::HEAD: return "HEAD"s; // unused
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