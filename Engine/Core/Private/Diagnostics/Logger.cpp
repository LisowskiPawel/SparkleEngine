#include "Diagnostics/Logger.h"

#include "Environment/EnvironmentVariables.h"
#include "Paths/ExecutablePaths.h"
#include "Paths/PathUtils.h"
#include "Strings/StringUtils.h"

#include <chrono>
#include <ctime>
#include <format>
#include <mutex>

#include <spdlog/sinks/dist_sink.h>
#include <spdlog/sinks/msvc_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_sinks.h>

namespace Logging
{
	static const std::shared_ptr<spdlog::sinks::dist_sink_mt>& LogSinks()
	{
		static const auto sinks = []
		{
			auto output = std::make_shared<spdlog::sinks::dist_sink_mt>();
			output->add_sink(std::make_shared<spdlog::sinks::stderr_sink_mt>());
			output->add_sink(std::make_shared<spdlog::sinks::msvc_sink_mt>());
			output->set_pattern("[%n] [%l] %s:%# %v");
			return output;
		}();
		return sinks;
	}

	static std::filesystem::path ResolveLogFile(const std::filesystem::path& directory)
	{
		std::string overrideName;
		if (Environment::TryGetVariable("SPARKLE_LOG_FILE", overrideName))
		{
			const auto file = Paths::Normalize(directory / Strings::ToWide(overrideName));
			if (Paths::IsUnderRoot(file, directory))
			{
				return file;
			}
		}
		const auto time = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
		std::tm localTime{};
		localtime_s(&localTime, &time);
		char timestamp[24]{};
		std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", &localTime);
		auto filename = Filesystem::GetExecutablePath().stem();
		filename += std::format("_{}.log", timestamp);
		return directory / filename;
	}

	void ConfigureFileLogging(const std::filesystem::path& directory) noexcept
	{
		try
		{
			static const auto file = [&directory]
			{
				auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(ResolveLogFile(directory).string(), 5 * 1024 * 1024, 2);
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
		auto logger = std::make_shared<spdlog::logger>("SparkleCore", LogSinks());
		std::string level;
		const bool bConfigured = Environment::TryGetVariable("SPARKLE_LOG_LEVEL", level);
		logger->set_level(bConfigured ? spdlog::level::from_str(Strings::ToLowerCopy(level)) : spdlog::level::info);
		logger->flush_on(spdlog::level::err);
		spdlog::set_default_logger(logger);
		return logger;
	}

	std::shared_ptr<spdlog::logger> LogCategory::GetLogger() const noexcept
	{
		try
		{
			static const auto coreLogger = CreateCoreLogger();
			static std::mutex categoryMutex;
			std::lock_guard lock(categoryMutex);
			const std::string name(m_name);
			if (auto existing = spdlog::get(name))
			{
				return existing;
			}
			auto logger = coreLogger->clone(name);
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
