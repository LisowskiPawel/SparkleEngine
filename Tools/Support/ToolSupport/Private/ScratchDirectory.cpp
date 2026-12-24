#include "ToolSupport/Public/ScratchDirectory.h"

#include "Core/Public/Diagnostics/Error.h"

#include <Windows.h>
#include <chrono>
#include <format>

namespace SparkleTools
{
	ScratchDirectory::ScratchDirectory(const std::filesystem::path& parent, std::string_view prefix)
	{
		std::filesystem::create_directories(parent);
		const auto clock = std::chrono::steady_clock::now().time_since_epoch().count();
		m_path = parent / std::format("{}{:x}-{:x}", prefix, GetCurrentProcessId(), clock);
		if (!std::filesystem::create_directory(m_path))
		{
			throw Diagnostics::Error("Tool scratch storage requires a fresh directory.");
		}
	}

	ScratchDirectory::~ScratchDirectory() noexcept
	{
		if (m_bCanRemove)
		{
			// Leave inaccessible staging available for inspection. Links are removed without following them.
			std::error_code error;
			std::filesystem::remove_all(m_path, error);
		}
	}

	void ScratchDirectory::Settle(bool bChildSettled) noexcept
	{
		m_bCanRemove = bChildSettled;
	}
}
