#ifndef HTTPRULES_HPP
# define HTTPRULES_HPP

# include <string_view>

constexpr std::size_t CRLF_LEN = 2;
constexpr std::size_t HEADER_BODY_SEP_LEN = 4;

/**
 * @brief Validates HTTP syntax according to RFC 9110, RFC 9112 and URI syntax.
 *
 *
 */
class HTTPRules
{
	protected:
		// Validates the entire request line `method SP request-target SP HTTP-version`.
		static bool isRequestLine(std::string_view str) noexcept;
		static bool isMethod(std::string_view str) noexcept;
		static bool isRequestTarget(std::string_view str) noexcept;
		static bool isHTTPVersion(std::string_view str) noexcept;
		static bool isHTTPName(std::string_view str) noexcept;

		// TODO
		static bool isFieldContent(std::string_view str) noexcept;

		// URI Components
		static bool isOriginForm(std::string_view str) noexcept;
		static bool isAbsolutePath(std::string_view str) noexcept;
		static bool isQuery(std::string_view str) noexcept;
		static bool isFragment(std::string_view str) noexcept;
		static bool isSegment(std::string_view str) noexcept;
		static bool isPchar(std::string_view str) noexcept;

		// Chunked Components
		static bool isChunkedBody(std::string_view) noexcept;
		static bool isChunk(std::string_view str) noexcept;
		static bool isChunkSize(std::string_view str) noexcept;
		static bool isLastChunk(std::string_view str) noexcept;
		static bool isChunkData(std::string_view str) noexcept;
		static bool isChunkExt(std::string_view str) noexcept; // Ext - Extension
		static bool isChunkExtName(std::string_view chr) noexcept;
		static bool isChunkExtVal(std::string_view str) noexcept;

		// Quotation
		static bool isQuotedString(std::string_view str) noexcept;
		static bool isQDText(unsigned char chr) noexcept;
		static bool isQuotedPair(std::string_view str) noexcept;

		static bool isToken(std::string_view str) noexcept;
		static bool isTChar(unsigned char chr) noexcept;
		static bool isVChar(unsigned char chr) noexcept;
		static bool isPctEncoded(std::string_view str) noexcept;
		static bool isUnreserved(unsigned char chr) noexcept;
		static bool isReserved(unsigned char chr) noexcept;
		static bool isGenDelims(unsigned char chr) noexcept;
		static bool isSubDelims(unsigned char chr) noexcept;
		static bool isOctet(unsigned char chr) noexcept;
		static bool isAlpha(unsigned char chr) noexcept;
		static bool isDigit(unsigned char chr) noexcept;
		static bool isXDigit(unsigned char chr) noexcept;
		static bool isOBS(unsigned char chr) noexcept; // OBS - Obsolete

		// Whitespace Check
		static bool isOWS(std::string_view str) noexcept; // OWS - Optional White Space
		static bool isRWS(std::string_view str) noexcept; // RWS - Required White Space
		static bool isBWS(std::string_view str) noexcept; // BWS - Bad White Space

	private:
		static bool isPcharChar(unsigned char chr) noexcept;
		static std::string_view trimBWS(std::string_view str) noexcept;
		static std::size_t skipBWS(std::string_view str, std::size_t idx) noexcept;
};

#endif /* HTTPRULES_HPP */

