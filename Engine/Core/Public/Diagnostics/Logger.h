#pragma once

#include "Core/Public/CoreAPI.h"

#include <memory>
#include <string_view>

#include <spdlog/spdlog.h>

namespace Logging
{
	class LogCategory final
	{
	public:
		constexpr explicit LogCategory(std::string_view name) noexcept :
		    m_name(name)
		{
		}

		SPARKLE_CORE_API std::shared_ptr<spdlog::logger> GetLogger() const noexcept;
		SPARKLE_CORE_API std::shared_ptr<spdlog::logger> operator->() const noexcept;

	private:
		std::string_view m_name;
	};

	// Acquire a named engine-owned logger and log through SPDLOG_LOGGER_* macros.
	// SparkleCore owns bootstrap, sink policy, and logger lifetime.
	SPARKLE_CORE_API void Initialize() noexcept;
}

#define SPARKLE_DEFINE_LOG_CATEGORY_STATIC(category_name, logger_name) \
	static constexpr ::Logging::LogCategory category_name              \
	{                                                                  \
		logger_name                                                    \
	}
