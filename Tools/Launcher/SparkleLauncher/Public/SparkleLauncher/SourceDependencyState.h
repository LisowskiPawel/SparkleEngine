#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace SparkleLauncher
{
	struct SourceDependencyEntry
	{
		std::string Id;
		std::string Label;
		std::string Version;
		std::string CacheDirectoryName;
		std::vector<std::string> RequiredRelativePaths;
		bool bEnabled = false;
		bool bRequired = false;
		std::string ExpectedGitRevision;
	};

	enum class SourceDependencyCacheState : std::uint8_t
	{
		Available,
		Missing,
		Incomplete,
		Unavailable
	};

	struct SourceDependencyObservation
	{
		const SourceDependencyEntry& Dependency;
		SourceDependencyCacheState State;
		std::string Detail;
	};

	const std::vector<SourceDependencyEntry>& GetSourceDependencies();
	std::vector<SourceDependencyObservation> ObserveSourceDependencies(const std::filesystem::path& workspaceRoot);
	std::optional<std::string> FindUnavailableSourceDependency(const std::filesystem::path& workspaceRoot);
}
