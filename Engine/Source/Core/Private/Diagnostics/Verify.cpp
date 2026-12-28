// Fatal failure reporting: records why the process cannot continue and ends it.

#include "PCH.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Core/Public/Diagnostics/Logger.h"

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
			const bool bLogCritical = category && category->should_log(spdlog::level::critical);
			if (bLogCritical)
			{
				category->log(spdlog::source_loc{file, static_cast<int>(line), ""}, spdlog::level::critical, message);
				category->flush();
				bReported = true;
			}
		}
		catch (...)
		{
		}

		if (!bReported)
		{
			std::fprintf(stderr, "%s:%u: ", file != nullptr ? file : "", static_cast<unsigned>(line));
			auto* const messageData = message.data();
			const auto messageLength = message.size();
			std::fwrite(messageData, 1, messageLength, stderr);
			std::fputc('\n', stderr);
			std::fflush(stderr);
		}

#if !defined(NDEBUG)
		const bool bIsDebuggerPresent = ::IsDebuggerPresent();
		if (bIsDebuggerPresent)
		{
			::DebugBreak();
		}
#endif

		std::abort();
	}
}
