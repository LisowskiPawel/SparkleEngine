#include "SparkleLauncher/ToolResolver.h"

#include "Core/Public/Environment/EnvironmentVariables.h"

#include <array>
#include <optional>
#include <sstream>
#include <system_error>
#include <vector>

namespace SparkleLauncher
{
	struct KnownToolDescription final
	{
		KnownTool Tool = KnownTool::CMake;
		const char* DisplayName = "Unknown";
		const char* OverrideEnvironment = nullptr;
		std::array<const char*, 4> ExecutableNames{};
	};

	static constexpr KnownToolDescription kKnownTools[] = {
	    {KnownTool::CMake, "CMake", "SPARKLE_CMAKE_EXE", {"cmake.exe", "cmake"}},
	    {KnownTool::Ninja, "Ninja", "SPARKLE_NINJA_EXE", {"ninja.exe", "ninja"}},
	    {KnownTool::Git, "Git", "SPARKLE_GIT_EXE", {"git.exe", "git"}},
	};

	static const KnownToolDescription& DescribeTool(KnownTool tool) noexcept
	{
		for (const KnownToolDescription& description : kKnownTools)
		{
			if (description.Tool == tool)
			{
				return description;
			}
		}

		static constexpr KnownToolDescription unknown{};
		return unknown;
	}

	static void AddEnvironmentPath(std::vector<std::filesystem::path>& candidates, const char* environmentName, const std::filesystem::path& relativePath = {})
	{
		std::string root;
		const bool bHasRoot = Environment::TryGetVariable(environmentName, root);
		if (bHasRoot)
		{
			candidates.push_back(std::filesystem::path(root) / relativePath);
		}
	}

	static std::vector<std::filesystem::path> GetKnownInstallCandidates(KnownTool tool)
	{
		std::vector<std::filesystem::path> candidates;
		std::string overridePath;
		if (Environment::TryGetVariable(DescribeTool(tool).OverrideEnvironment, overridePath))
		{
			candidates.emplace_back(overridePath);
		}

		switch (tool)
		{
			case KnownTool::CMake:
				AddEnvironmentPath(candidates, "ProgramFiles", std::filesystem::path("CMake") / "bin" / "cmake.exe");
				break;
			case KnownTool::Ninja:
				AddEnvironmentPath(candidates, "ProgramFiles", std::filesystem::path("CMake") / "bin" / "ninja.exe");
				break;
			case KnownTool::Git:
				AddEnvironmentPath(candidates, "ProgramFiles", std::filesystem::path("Git") / "cmd" / "git.exe");
				break;
		}

		return candidates;
	}

	static std::optional<std::filesystem::path> FindExistingExecutable(const std::vector<std::filesystem::path>& candidates)
	{
		std::error_code errorCode;
		for (const std::filesystem::path& candidate : candidates)
		{
			if (std::filesystem::exists(candidate, errorCode) && std::filesystem::is_regular_file(candidate, errorCode))
			{
				return candidate;
			}
			errorCode.clear();
		}
		return std::nullopt;
	}

	static std::vector<std::filesystem::path> GetExecutableSearchPath()
	{
		std::vector<std::filesystem::path> searchPaths;
		std::string pathValue;
		if (!Environment::TryGetVariable("PATH", pathValue))
		{
			return searchPaths;
		}

#if defined(_WIN32)
		constexpr char separator = ';';
#else
		constexpr char separator = ':';
#endif
		std::stringstream stream(pathValue);
		std::string segment;
		while (std::getline(stream, segment, separator))
		{
			if (!segment.empty())
			{
				searchPaths.emplace_back(segment);
			}
		}

		return searchPaths;
	}

	static std::optional<std::filesystem::path> FindExecutableOnPath(std::string_view executableName)
	{
		std::error_code errorCode;
		for (const std::filesystem::path& directory : GetExecutableSearchPath())
		{
			std::filesystem::path candidate = directory / std::string(executableName);
			if (std::filesystem::exists(candidate, errorCode) && std::filesystem::is_regular_file(candidate, errorCode))
			{
				return candidate;
			}
		}

		return std::nullopt;
	}

	ToolResolveResult ResolveKnownTool(KnownTool tool)
	{
		ToolResolveResult result;

		for (const char* candidateName : DescribeTool(tool).ExecutableNames)
		{
			if (candidateName == nullptr)
			{
				break;
			}
			if (const std::optional<std::filesystem::path> path = FindExecutableOnPath(candidateName))
			{
				result.bFound = true;
				result.Path = *path;
				return result;
			}
		}

		if (const std::optional<std::filesystem::path> path = FindExistingExecutable(GetKnownInstallCandidates(tool)))
		{
			result.bFound = true;
			result.Path = *path;
			return result;
		}

		result.FailureReason = std::string(DescribeTool(tool).DisplayName) + " executable was not found on PATH or in known install locations.";
		return result;
	}
}
