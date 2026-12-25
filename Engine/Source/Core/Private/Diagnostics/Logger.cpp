// Engine logging: named log categories and the destinations their messages reach.

#include "Core/Public/Diagnostics/Logger.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <chrono>
#include <ctime>
#include <format>

#include <spdlog/sinks/dist_sink.h>
#include <spdlog/sinks/msvc_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_sinks.h>

namespace Logging
{
	static constexpr std::size_t MaximumLogFileBytes = 5 * 1024 * 1024;
	static constexpr std::size_t RotatedLogFileCount = 2;

	static const std::shared_ptr<spdlog::sinks::dist_sink_mt>& LogSinks()
	{
		static const std::shared_ptr<spdlog::sinks::dist_sink_mt> sinks = []
		{
			auto output = std::make_shared<spdlog::sinks::dist_sink_mt>();
			output->add_sink(std::make_shared<spdlog::sinks::stderr_sink_mt>());
			output->add_sink(std::make_shared<spdlog::sinks::msvc_sink_mt>());
			output->set_pattern("[%n] [%l] %s:%# %v");
			return output;
		}();

		return sinks;
	}

	static std::filesystem::path BuildLogFilePath(const std::filesystem::path& directory)
	{
		const std::time_t time = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
		std::tm localTime{};
		localtime_s(&localTime, &time);
		char timestamp[24]{};
		std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", &localTime);

		std::filesystem::path filename = Filesystem::GetExecutablePath().stem();
		filename += std::format("_{}.log", timestamp);
		return directory / filename;
	}

	void ConfigureFileLogging(const std::filesystem::path& directory) noexcept
	{
		try
		{
			static const std::shared_ptr<spdlog::sinks::rotating_file_sink_mt> file = [&directory]
			{
				const std::string path = BuildLogFilePath(directory).string();
				auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(path, MaximumLogFileBytes, RotatedLogFileCount);
				sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] %s:%# %v");
				LogSinks()->add_sink(sink);
				return sink;
			}();
		}
		catch (const std::exception&)
		{
			// The console and debugger remain usable without a log file.
		}
	}

	static std::shared_ptr<spdlog::logger> CreateCoreLogger()
	{
		std::string configuredLevel;
		const bool bConfigured = Environment::TryGetVariable("SPARKLE_LOG_LEVEL", configuredLevel);
		const spdlog::level::level_enum level = bConfigured ? spdlog::level::from_str(Strings::ToLowerCopy(configuredLevel)) : spdlog::level::info;

		auto logger = std::make_shared<spdlog::logger>("SparkleCore", LogSinks());
		logger->set_level(level);
		logger->flush_on(spdlog::level::err);
		spdlog::set_default_logger(logger);
		return logger;
	}

	LogCategory CreateLogCategory(std::string_view name) noexcept
	{
		try
		{
			static const LogCategory coreLogger = CreateCoreLogger();
			return coreLogger->clone(std::string(name));
		}
		catch (...)
		{
			return spdlog::default_logger();
		}
	}
}
