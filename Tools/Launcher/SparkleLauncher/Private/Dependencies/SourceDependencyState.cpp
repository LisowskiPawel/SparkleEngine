#include "SparkleLauncher/SourceDependencyState.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "Dependencies/SourceDependencyCacheAccess.h"
#include "Dependencies/SourceDependencyFacts.h"
#include "ToolOutputPaths.h"

#include <cstdint>
#include <algorithm>
#include <system_error>

namespace SparkleLauncher
{
	static bool PathHasContent(const std::filesystem::path& path)
	{
		std::error_code errorCode;
		if (!std::filesystem::is_regular_file(path, errorCode) || errorCode)
		{
			return false;
		}

		const std::uintmax_t size = std::filesystem::file_size(path, errorCode);
		return !errorCode && size > 0;
	}

	struct SourceDependencySelection final
	{
		std::string_view Id;
		bool bEnabled;
		bool bRequired = false;
	};

	const std::vector<SourceDependencyEntry>& GetSourceDependencies()
	{
		static const std::vector<SourceDependencyEntry> dependencies = []
		{
			const WorkspaceFeatureSettings features = GetLauncherWorkspaceFeatureSettings();
			const SourceDependencySelection selection[]{
			    {"nlohmann_json", true, true},
			    {"cli11", true, true},
			    {"sdl3", true},
			    {"imgui", true},
			    {"spdlog", true, true},
			    {"boost-process", true, true},
			    {"enkits", true, true},
			    {"ozz_animation", true},
			    {"editor-icons", true, true},
			    {"cgltf", features.bContentPipelineEnabled},
			    {"mikktspace", features.bContentPipelineEnabled},
			    {"stb", features.bContentPipelineEnabled},
			    {"tinyexr", true},
			    {"zlib", true},
			    {"assimp", features.bContentPipelineEnabled},
			    {"directxtex", features.bContentPipelineEnabled},
			    {"shadermake", features.bShaderCompilerEnabled},
			    {"spirv-reflect", features.bShaderCompilerEnabled},
			    {"nvidia-nvapi", SPARKLE_SOURCE_NVAPI_ENABLED != 0},
			    {"nvidia-streamline", features.bNvidiaStreamlineEnabled},
			    {"winpixeventruntime", SPARKLE_SOURCE_PIX_ENABLED != 0},
			    {"vma", SPARKLE_SOURCE_VULKAN_ENABLED != 0},
			    {"d3d12ma", SPARKLE_SOURCE_D3D12_ENABLED != 0},
			};
			auto entries = BuildSourceDependencyEntries();
			for (auto& entry : entries)
			{
				const auto selected = std::find_if(std::begin(selection), std::end(selection), [&entry](const auto& candidate) { return candidate.Id == entry.Id; });
				if (selected != std::end(selection))
				{
					entry.bEnabled = selected->bEnabled;
					entry.bRequired = selected->bRequired;
				}
			}
			return entries;
		}();
		return dependencies;
	}

	static const std::string* FindMissingRequiredFile(const SourceDependencyEntry& dependency, const std::filesystem::path& directory)
	{
		const auto& required = dependency.RequiredRelativePaths;
		const auto missing = std::ranges::find_if(required, [&directory](const auto& file) { return !PathHasContent(directory / file); });
		return missing == required.end() ? nullptr : &*missing;
	}

	std::vector<SourceDependencyObservation> ObserveSourceDependencies(const std::filesystem::path& workspaceRoot)
	{
		const SourceDependencyCacheAccess reader(workspaceRoot, SourceDependencyCacheAccessMode::Read);
		const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		std::vector<SourceDependencyObservation> observations;
		for (const auto& dependency : GetSourceDependencies())
		{
			if (!reader.IsAcquired())
			{
				observations.push_back({dependency, SourceDependencyCacheState::Unavailable, reader.GetErrorMessage()});
				continue;
			}
			const auto directory = outputs.DependencyCacheRoot / dependency.CacheDirectoryName;
			if (const auto* missing = FindMissingRequiredFile(dependency, directory))
			{
				std::error_code error;
				const auto state = std::filesystem::exists(directory, error) ? SourceDependencyCacheState::Incomplete : SourceDependencyCacheState::Missing;
				observations.push_back({dependency, state, "Missing required file " + *missing + "."});
			}
			else
			{
				observations.push_back({dependency, SourceDependencyCacheState::Available, {}});
			}
		}
		return observations;
	}

	std::optional<std::string> FindUnavailableSourceDependency(const std::filesystem::path& workspaceRoot)
	{
		const SourceDependencyCacheAccess reader(workspaceRoot, SourceDependencyCacheAccessMode::Read);
		if (!reader.IsAcquired())
		{
			return reader.GetErrorMessage();
		}
		const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		for (const SourceDependencyEntry& dependency : GetSourceDependencies())
		{
			if (!dependency.bEnabled)
			{
				continue;
			}
			const auto directory = outputs.DependencyCacheRoot / dependency.CacheDirectoryName;
			if (const auto* missing = FindMissingRequiredFile(dependency, directory))
			{
				return dependency.Label + " source cache is missing " + *missing + ". Run Sync Code.";
			}
		}
		return std::nullopt;
	}
}
