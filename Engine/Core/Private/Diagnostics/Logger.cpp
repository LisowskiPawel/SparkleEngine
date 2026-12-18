#include "PCH.h"
#include "Logger.h"

#include "LoggerBootstrap.h"

#include <mutex>
#include <string>
#include <string_view>

namespace Logging
{
	static constexpr std::string_view kCoreLoggerName = "SparkleCore";

	static const std::shared_ptr<spdlog::logger>& GetCoreLogger()
	{
		static const auto logger = []
		{
			const auto sinks = CreateLoggerSinks();
			auto coreLogger = std::make_shared<spdlog::logger>(std::string(kCoreLoggerName), sinks.begin(), sinks.end());
			coreLogger->set_level(ReadConfiguredLoggerLevel());
			coreLogger->flush_on(spdlog::level::err);
			spdlog::set_default_logger(coreLogger);
			return coreLogger;
		}();
		return logger;
	}

	std::shared_ptr<spdlog::logger> LogCategory::GetLogger() const noexcept
	{
		try
		{
			static std::mutex categoryMutex;
			std::lock_guard lock(categoryMutex);
			const auto& coreLogger = GetCoreLogger();
			const std::string loggerName(m_name);
			if (auto existing = spdlog::get(loggerName))
			{
				return existing;
			}

			auto logger = coreLogger->clone(loggerName);
			spdlog::register_logger(logger);
			return logger;
		}
		catch (...)
		{
			return spdlog::default_logger();
		}
	}

	std::shared_ptr<spdlog::logger> LogCategory::operator->() const noexcept
	{
		return GetLogger();
	}

}
