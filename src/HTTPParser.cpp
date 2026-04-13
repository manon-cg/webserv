#include "HTTPParser.hpp"
#include "ft.hpp"
#include <algorithm>
#include <array>

HTTPParser::HTTPParser(std::string_view request) : request_(request)
{

}

std::expected<void, EHTTPStatusCode> HTTPParser::parseHTTPRequest() noexcept
{
	if (!isHTTPMessage(request_)) return std::unexpected(EHTTPStatusCode::BAD_REQUEST);

	auto request_line_ret = parseRequestLine();
	if (!request_line_ret.has_value())
	{
		std::unexpected(request_line_ret.error());
	}

	parseFieldLine();

	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::parseRequestLine() noexcept
{
	const std::size_t request_line_len = request_.find("\r\n");
	request_line_ = std::string_view(request_.data(), request_line_len);

	auto request_result = extractMethod();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	request_result = extractRequestTarget();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	request_result = extractHTTPVersion();
	if (!request_result.has_value())
	{
		return std::unexpected(request_result.error());
	}

	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::extractMethod() noexcept
{
	static const std::unordered_map<std::string_view, EMethod> method_map =
	{
		{"GET", EMethod::GET},
		{"HEAD", EMethod::HEAD},
		{"POST", EMethod::POST},
		{"DELETE", EMethod::DELETE},
	};
	const std::size_t space_pos = request_line_.find(' ');
	const std::string_view method_str = request_line_.substr(0, space_pos);
	auto method_map_it = method_map.find(method_str);
	if (method_map_it != method_map.end())
	{
		e_method_ = method_map_it->second;
	}
	else
	{
		return std::unexpected(EHTTPStatusCode::METHOD_NOT_ALLOWED);
	}

	return {};
}

/**
 * Currently never returns a status code since I don't know how I should check for the target.
 * Probably should be handled by the execution.
 */
std::expected<void, EHTTPStatusCode> HTTPParser::extractRequestTarget() noexcept
{
	const std::size_t first_space_pos = ft::findnth(request_line_, ' ', 0);
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);

	const std::size_t request_target_start = first_space_pos + 1;
	const std::size_t request_target_len = second_space_pos - request_target_start - 1;
	request_target_ = request_line_.substr(request_target_start, request_target_len);
	return {};
}

std::expected<void, EHTTPStatusCode> HTTPParser::extractHTTPVersion() noexcept
{
	constexpr std::size_t HTTP_VERSION_SUPPORT_COUNT = 1;
	const std::array<std::string_view, HTTP_VERSION_SUPPORT_COUNT> http_versions =
	{
		{"HTTP/1.1"},
	};
	const std::size_t second_space_pos = ft::findnth(request_line_, ' ', 1);
	const std::size_t http_version_start = second_space_pos;
	const std::size_t http_version_len = request_line_.length() - http_version_start;
	http_version_ = request_line_.substr(http_version_start, http_version_len);
	for (std::string_view http_version : http_versions)
	{
		if (http_version == http_version_)
		{
			return {};
		}
	}

	return std::unexpected(EHTTPStatusCode::HTTP_VERSION_NOT_SUPPORTED);
}

std::expected<void, EHTTPStatusCode> HTTPParser::parseFieldLine() noexcept
{
	const std::size_t field_line_body_seperator_pos = request_.find("\r\n\r\n");
	const std::size_t field_line_start = request_line_.length() + CRLF_LEN;
	const std::size_t field_line_len = field_line_body_seperator_pos - field_line_start + CRLF_LEN;
	field_line_ = std::string_view(request_.data() + field_line_start, field_line_len);
	std::cout << field_line_;

	const std::size_t crlf_count = ft::countOccurrences(field_line_, "\r\n");
	field_line_map_.reserve(crlf_count);

	std::size_t idx = 0;
	const std::size_t len = field_line_.length();

	while (idx < len)
	{
		const std::size_t colon_pos = field_line_.find(':', idx);
		const std::size_t field_name_start = idx;
		const std::size_t field_name_len = colon_pos - field_name_start;
		const std::string_view field_name = field_line_.substr(field_name_start, field_name_len);

		idx = colon_pos + 1;

		const std::size_t crlf_pos = field_line_.find("\r\n", idx);
		const std::size_t field_value_start = idx;
		const std::size_t field_value_len = crlf_pos - field_value_start;
		const std::string_view field_value = field_line_.substr(field_value_start, field_value_len);

		std::size_t start = 0;
		std::size_t i = 0;
		while (i < field_value_len)
		{
			if (isDQUOTE(static_cast<unsigned char>(field_value[i])))
			{
				do
				{
					if (static_cast<unsigned char>(field_value[i]) == '\\')
					{
						i += 1;
					}
					i += 1;
				} while (i < field_value_len && !isDQUOTE(static_cast<unsigned char>(field_value[i])));

				const std::string_view element_raw = field_value.substr(start, i - start);
				const std::string_view element_trimmed = trimWS(element_raw);
				field_line_map_[field_name].push_back(element_trimmed);
				start = i + 1;
			}
			else if (static_cast<unsigned char>(field_value[i]) == ',')
			{
				const std::string_view element_raw = field_value.substr(start, i - start);
				const std::string_view element_trimmed = trimWS(element_raw);
				field_line_map_[field_name].push_back(element_trimmed);
				start = i + 1;
			}
			i += 1;
		}
		if (start < field_value_len)
		{
			const std::string_view element_raw = field_value.substr(start, i - start);
			const std::string_view element_trimmed = trimWS(element_raw);
			field_line_map_[field_name].push_back(element_trimmed);
		}

		idx = crlf_pos + CRLF_LEN;
	}

	return {};
}

std::string_view HTTPParser::getRequestLine() const
{
	return request_line_;
}

EMethod HTTPParser::getMethod() const
{
	return e_method_;
}

std::string_view HTTPParser::getRequestTarget() const
{
	return request_target_;
}

std::string_view HTTPParser::getHTTPVersion() const
{
	return http_version_;
}

std::size_t HTTPParser::CaseInsensitiveHash::operator()(std::string_view str) const
{
	std::size_t hash = 0;
	for (const char chr : str)
	{
		const unsigned char uchr = static_cast<unsigned char>(chr);
		hash ^= std::hash<unsigned char>{}(ft::tolower(uchr)) + GOLDEN_RATIO + (hash << 6) + (hash >> 2);
	}
	return hash;
}

bool HTTPParser::CaseInsensitiveEqual::operator()(std::string_view lhs, std::string_view rhs) const
{
	return std::ranges::equal(lhs, rhs,
		[](const char a, const char b)
		{
			const unsigned char ua = static_cast<unsigned char>(a);
			const unsigned char ub = static_cast<unsigned char>(b);
			return ft::tolower(ua) == ft::tolower(ub);
		});
}