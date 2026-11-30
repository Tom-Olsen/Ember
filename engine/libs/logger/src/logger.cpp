#include "logger.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include <cstdio>
#include <cstdlib>
#include <exception>



namespace emberLogger
{
	// Public methods:
	// Getters:
	std::shared_ptr<spdlog::logger>& Logger::GetCoreLogger()
	{
		static std::shared_ptr<spdlog::logger> pCoreLogger = CreateCoreLogger();
		return pCoreLogger;
	}

	// Fatal errors:
	[[noreturn]] void Logger::TerminateWithCurrentException(const char* context) noexcept
	{
		// Print directly to stderr so fatal reporting also works before the logger is initialized.
		try
		{
			throw;
		}
		catch (const std::exception& exception)
		{
			std::fprintf(stderr, "Fatal exception in %s: %s\n", context, exception.what());
		}
		catch (...)
		{
			std::fprintf(stderr, "Fatal exception in %s: unknown exception\n", context);
		}
		std::fflush(stderr);
		std::_Exit(EXIT_FAILURE);
	}



	// Private methods:
	// Creation:
	std::shared_ptr<spdlog::logger> Logger::CreateCoreLogger()
	{
		//spdlog::set_pattern("%^[%s:%#] [%T] %n: %v%$"); // this needs some extra stuff to work
		spdlog::set_pattern("%^[%T] %n: %v%$");
		std::shared_ptr<spdlog::logger> pCoreLogger = spdlog::stdout_color_mt("Ember");
		pCoreLogger->set_level(spdlog::level::trace);
		return pCoreLogger;
	}
}