#include "Build/CMakeBuildTree.h"

#include "Build/Toolchains/CMakeGeneratorModel.h"
#include "Core/Public/Strings/StringUtils.h"
#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "SparkleLauncher/BuildProfileCatalog.h"
#include "ToolOutputPaths.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <system_error>

namespace SparkleLauncher
{
	using CMakeCache = std::map<std::string, std::string, std::less<>>;

	static CMakeCache ReadCMakeCache(const std::filesystem::path& path)
	{
		CMakeCache cache;
		std::ifstream stream(path);
		for (std::string line; std::getline(stream, line);)
		{
			if (line.empty() || line.starts_with("//") || line.starts_with('#'))
			{
				continue;
			}
			const auto type = line.find(':');
			const auto value = line.find('=', type);
			if (value != std::string::npos)
			{
				cache.emplace(line.substr(0, type), line.substr(value + 1));
			}
		}
		return cache;
	}

	static std::string_view CacheValue(const CMakeCache& cache, std::string_view key)
	{
		const auto found = cache.find(key);
		return found == cache.end() ? std::string_view{} : found->second;
	}

	static bool CachePathMatches(const CMakeCache& cache, std::string_view key, const std::filesystem::path& path)
	{
		const auto cached = CacheValue(cache, key);
		const auto actual = std::filesystem::path(Strings::ToWide(cached)).lexically_normal();
		return Strings::ToLowerCopy(Strings::ToNarrow(actual.generic_wstring())) == Strings::ToLowerCopy(Strings::ToNarrow(path.lexically_normal().generic_wstring()));
	}

	static std::string CheckCacheIdentity(const CMakeCache& cache, const std::filesystem::path& workspace, const BuildToolchainStatus& toolchain)
	{
		if (!CachePathMatches(cache, "CMAKE_HOME_DIRECTORY", workspace))
		{
			return "CMake cache belongs to another source directory.";
		}
		if (CacheValue(cache, "CMAKE_GENERATOR") != toolchain.Generator || CacheValue(cache, "CMAKE_GENERATOR_PLATFORM") != GetCMakeCachePlatformValue(toolchain)
		    || CacheValue(cache, "CMAKE_GENERATOR_TOOLSET") != GetCMakeCacheToolsetValue(toolchain))
		{
			return "CMake cache generator, platform or compiler toolset differs from the selected build.";
		}
		const auto configs = CacheValue(cache, "CMAKE_CONFIGURATION_TYPES");
		if (!configs.empty())
		{
			const auto configured = ";" + std::string(configs) + ";";
			if (!std::ranges::all_of(GetBuildProfileCatalog(), [&configured](const auto& profile) { return configured.find(";" + profile.Name + ";") != std::string::npos; }))
			{
				return "CMake cache does not contain the supported build profiles.";
			}
		}
		const auto qtKit = CacheValue(cache, "Qt6_DIR");
		if (!toolchain.QtRootPath.empty() && !qtKit.empty() && !qtKit.ends_with("-NOTFOUND") && !CachePathMatches(cache, "Qt6_DIR", toolchain.QtRootPath / "lib/cmake/Qt6"))
		{
			return "CMake cache uses a different Qt kit.";
		}
		if (!toolchain.VulkanSdkRoot.empty() && !CacheValue(cache, "Vulkan_INCLUDE_DIR").empty()
		    && (!CachePathMatches(cache, "Vulkan_INCLUDE_DIR", toolchain.VulkanSdkRoot / "Include") || !CachePathMatches(cache, "Vulkan_LIBRARY", toolchain.VulkanSdkRoot / "Lib/vulkan-1.lib")))
		{
			return "CMake cache uses a different Vulkan SDK.";
		}
		if (!toolchain.ShaderCompilerSdkRoot.empty())
		{
			for (const auto* sdk : {"DXC_SDK_ROOT", "SLANG_SDK_ROOT", "SPIRV_TOOLS_SDK_ROOT"})
			{
				if (!CacheValue(cache, sdk).empty() && !CachePathMatches(cache, sdk, toolchain.ShaderCompilerSdkRoot))
				{
					return "CMake cache uses a different shader compiler SDK.";
				}
			}
		}
		return {};
	}

	static bool HasGeneratedBuild(const std::filesystem::path& build, std::string_view generator)
	{
		std::error_code error;
		if (CMakeGeneratorProducesSolution(generator))
		{
			return std::filesystem::is_regular_file(build / "CMakeFiles/generate.stamp", error)
			    && (std::filesystem::is_regular_file(build / "Sparkle.slnx", error) || std::filesystem::is_regular_file(build / "Sparkle.sln", error));
		}
		return std::filesystem::is_regular_file(build / "build.ninja", error);
	}

	static bool MatchesWorkspaceFeatures(const CMakeCache& cache)
	{
		const auto features = GetLauncherWorkspaceFeatureSettings();
		return CacheValue(cache, "SPARKLE_ENABLE_CONTENT_PIPELINE") == (features.bContentPipelineEnabled ? "ON" : "OFF")
		    && CacheValue(cache, "SPARKLE_ENABLE_SHADER_COMPILER") == (features.bShaderCompilerEnabled ? "ON" : "OFF")
		    && CacheValue(cache, "SPARKLE_ENABLE_NVIDIA_STREAMLINE") == (features.bNvidiaStreamlineEnabled ? "ON" : "OFF");
	}

	CMakeBuildTree InspectCMakeBuildTree(const BuildWorkspaceOperationRequest& request, const BuildToolchainStatus& toolchain)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(request.WorkspaceRoot);
		const auto path = outputs.BuildRoot / "CMakeCache.txt";
		std::error_code error;
		if (!std::filesystem::exists(path, error) && !error)
		{
			return {};
		}

		const auto cache = ReadCMakeCache(path);
		if (!CachePathMatches(cache, "CMAKE_CACHEFILE_DIR", outputs.BuildRoot))
		{
			return {.Incompatibility = "CMake cache belongs to another build directory."};
		}
		const auto incompatibility = CheckCacheIdentity(cache, request.WorkspaceRoot.lexically_normal(), toolchain);
		if (!incompatibility.empty())
		{
			return {.Incompatibility = incompatibility};
		}
		return {.bGenerated = HasGeneratedBuild(outputs.BuildRoot, toolchain.Generator) && MatchesWorkspaceFeatures(cache)};
	}
}
