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

}

#define SPARKLE_DEFINE_LOG_CATEGORY_STATIC(category_name, logger_name) \
	static constexpr ::Logging::LogCategory category_name              \
	{                                                                  \
		logger_name                                                    \
	}
