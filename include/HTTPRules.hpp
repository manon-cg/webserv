#ifndef HTTPRULES_HPP
# define HTTPRULES_HPP

# include <string_view>

class HTTPRules
{
	public:
		// HTTPRules() = delete;
	protected:
		static constexpr bool isVChar(unsigned char chr) noexcept;
		static constexpr bool isTChar(unsigned char chr) noexcept;
		static constexpr bool isOWS(unsigned char chr) noexcept;
		static constexpr bool isAlpha(unsigned char chr) noexcept;
		static constexpr bool isDigit(unsigned char chr) noexcept;

		static constexpr bool isValidFieldContent(std::string_view str) noexcept;
};

#endif /* HTTPRULES_HPP */
