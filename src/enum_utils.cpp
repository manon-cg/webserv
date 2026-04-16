#include "enum_utils.hpp"

constexpr std::string_view toStringView(EHTTPStatusCode code) noexcept
{
	switch (code)
	{
		case EHTTPStatusCode::OK: return "200 OK";
		case EHTTPStatusCode::CREATED: return "201 Created";
		case EHTTPStatusCode::BAD_REQUEST: return "400 Bad Request";
		case EHTTPStatusCode::UNAUTHORIZED: return "401 Unauthorized";
		case EHTTPStatusCode::FORBIDDEN: return "403 Forbidden";
		case EHTTPStatusCode::NOT_FOUND: return "404 Not Found";
		case EHTTPStatusCode::METHOD_NOT_ALLOWED: return "405 Method Not Allowed";
		case EHTTPStatusCode::REQUEST_TIMEOUT: return "408 Request Timeout";
		case EHTTPStatusCode::CONTENT_TOO_LARGE: return "413 Content Too Large";
		case EHTTPStatusCode::URI_TOO_LONG: return "414 URI Too Long";
		case EHTTPStatusCode::UNSUPPORTED_MEDIA_TYPE: return "415 Unsupported Media Type";
		case EHTTPStatusCode::IM_A_TEAPOT: return "418 I'm A Teapot";
		case EHTTPStatusCode::INTERNAL_SERVER_ERROR: return "500 Internal Server Error";
		case EHTTPStatusCode::NOT_IMPLEMENTED: return "501 Not Implemented";
		case EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED: return "505 HTTP Version Not Supported";

		default: break;
	}
	return "How did we get here?";
}