#ifndef LOGGER_HPP
#define LOGGER_HPP

#include "colors.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
#include <sstream>

namespace logger
{
	enum class Level
	{
		OFF,   // Turn off Debugging.
		FATAL, // Severe errors with premature termination.
		ERROR, // Runtime errors or unexpected conditions.
		WARN,  // Undesireable or unexpected runtime situations.
		INFO,  // Interesting runtime events.
		DEBUG, // Detailed information on the flow through the system.
		TRACE, // Very detailed information.
	};

	inline Level max_level = Level::TRACE;

	namespace detail
	{
		template<typename... Args>
		std::string concat(Args&&... args)
		{
			std::ostringstream oss;
			(oss << ... << args);
			return oss.str();
		}

		inline void emit(Level level, const std::source_location& location, const std::string& tag,
						 const std::string& message)
		{
			if (level > max_level) return;
			if (level <= Level::WARN)
			{
				// clang-format off
				std::cerr << tag << " "
						  << location.file_name() << '('
						  << location.line() << ':'
						  << location.column() << ") `"
						  << location.function_name() << "`: "
						  << message << '\n';
				// clang-format on
			}
			else
			{
				std::cerr << tag << " " << message << "\n";
			}
		}
	} // namespace detail

	template<typename... Args>
	struct fatal
	{
			fatal(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::FATAL, location, BG_RED "[Fatal]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	fatal(Args&&...) -> fatal<Args...>;

	template<typename... Args>
	struct error
	{
			error(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::ERROR, location, RED "[Error]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	error(Args&&...) -> error<Args...>;

	template<typename... Args>
	struct warn
	{
			warn(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::WARN, location, YELLOW "[Warn]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	warn(Args&&...) -> warn<Args...>;

	template<typename... Args>
	struct info
	{
			info(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::INFO, location, BLUE "[Info]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	info(Args&&...) -> info<Args...>;

	template<typename... Args>
	struct debug
	{
			debug(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::DEBUG, location, CYAN "[Debug]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	debug(Args&&...) -> debug<Args...>;

	template<typename... Args>
	struct trace
	{
			trace(Args&&... args, std::source_location location = std::source_location::current())
			{
				detail::emit(Level::TRACE, location, WHITE "[Trace]" RESET, detail::concat(args...));
			}
	};

	template<typename... Args>
	trace(Args&&...) -> trace<Args...>;

} // namespace logger

#endif /* LOGGER_HPP */