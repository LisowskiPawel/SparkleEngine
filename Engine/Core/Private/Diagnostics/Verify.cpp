#include "PCH.h"
#include "Diagnostics/Verify.h"

#include "Diagnostics/Logger.h"

#include <cstdio>
#include <cstdlib>

#include <Windows.h>

namespace Diagnostics
{
	[[noreturn]] void Fatal(const Logging::LogCategory& category, const char* file, std::uint32_t line, std::string_view message) noexcept
	{
		bool bReported = false;
		try
		{
			const auto logger = category.GetLogger();
			if (logger && logger->should_log(spdlog::level::critical))
			{
				logger->log(spdlog::source_loc{file, static_cast<int>(line), ""}, spdlog::level::critical, message);
				logger->flush();
				bReported = true;
			}
		}
		catch (...)
		{
		}
		if (!bReported)
		{
			std::fprintf(stderr, "%s:%u: ", file != nullptr ? file : "", static_cast<unsigned>(line));
			std::fwrite(message.data(), 1, message.size(), stderr);
			std::fputc('\n', stderr);
			std::fflush(stderr);
		}
#if !defined(NDEBUG)
		if (::IsDebuggerPresent())
		{
			::DebugBreak();
		}
#endif
		std::abort();
	}
}
