#ifndef HTTPRULES_HPP
# define HTTPRULES_HPP

# include <string_view>

class HTTPRules
{
	public:
		// HTTPRules() = delete;
	protected:
		static constexpr bool isTChar(unsigned char chr) noexcept;
		static constexpr bool isVChar(unsigned char chr) noexcept;
		static constexpr bool isPchar(std::string_view str, std::size_t pos = 0) noexcept;
		static constexpr bool isPcharChar(unsigned char chr) noexcept;
		static constexpr bool isQuery(std::string_view str) noexcept;
		static constexpr bool isFragment(std::string_view str) noexcept;
		static constexpr bool isPctEncoded(std::string_view str) noexcept;
		static constexpr bool isUnreserved(unsigned char chr) noexcept;
		static constexpr bool isReserved(unsigned char chr) noexcept;
		static constexpr bool isGenDelims(unsigned char chr) noexcept;
		static constexpr bool isSubDelims(unsigned char chr) noexcept;
		static constexpr bool isOWS(unsigned char chr) noexcept;

		static constexpr bool isAlpha(unsigned char chr) noexcept;
		static constexpr bool isDigit(unsigned char chr) noexcept;
		static constexpr bool isXDigit(unsigned char chr) noexcept;

		static constexpr bool isValidFieldContent(std::string_view str) noexcept;
		static constexpr bool isValidRequestLine(std::string_view str) noexcept;
};

#endif /* HTTPRULES_HPP */
