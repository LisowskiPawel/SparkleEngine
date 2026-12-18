#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace SparkleLauncher
{
	enum class KnownTool : std::uint8_t
	{
		CMake,
		Ninja,
		Git
	};

	struct ToolResolveResult
	{
		bool bFound = false;
		std::filesystem::path Path;
		std::string FailureReason;
	};

	ToolResolveResult ResolveKnownTool(KnownTool tool);
}
