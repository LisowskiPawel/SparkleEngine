#include "Build/CMakeBuildTree.h"

#include "Build/CMakeWorkflowProcessRequests.h"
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
		if (CacheValue(cache, "CMAKE_GENERATOR") != kWorkspaceCMakeGenerator)
		{
			return "CMake cache uses a different generator. The workspace requires Ninja Multi-Config.";
		}
		if (!CachePathMatches(cache, "CMAKE_MAKE_PROGRAM", toolchain.NinjaPath))
		{
			return "CMake cache uses a different Ninja executable.";
		}
		if (!CachePathMatches(cache, "CMAKE_C_COMPILER", toolchain.ClangClPath) || !CachePathMatches(cache, "CMAKE_CXX_COMPILER", toolchain.ClangClPath))
		{
			return "CMake cache uses a different clang-cl compiler.";
		}
		if (CacheValue(cache, "CMAKE_LINKER_TYPE") != "LLD" || !CachePathMatches(cache, "CMAKE_LINKER", toolchain.LldLinkPath))
		{
			return "CMake cache uses a different linker.";
		}
		if (!CachePathMatches(cache, "CMAKE_RC_COMPILER", toolchain.ResourceCompilerPath) || !CachePathMatches(cache, "CMAKE_ASM_MASM_COMPILER", toolchain.AssemblerPath))
		{
			return "CMake cache uses a different Windows SDK or VC toolset.";
		}
		const auto configured = ";" + std::string(CacheValue(cache, "CMAKE_CONFIGURATION_TYPES")) + ";";
		if (!std::ranges::all_of(GetBuildProfileCatalog(), [&configured](const auto& profile) { return configured.find(";" + profile.Name + ";") != std::string::npos; }))
		{
			return "CMake cache does not contain the supported build profiles.";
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

	static bool HasGeneratedBuild(const std::filesystem::path& build)
	{
		return std::ranges::all_of(
		    GetBuildProfileCatalog(),
		    [&build](const auto& profile)
		    {
			    std::error_code error;
			    return std::filesystem::is_regular_file(build / ("build-" + profile.Name + ".ninja"), error);
		    });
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
		return {.bGenerated = HasGeneratedBuild(outputs.BuildRoot)};
	}
}
