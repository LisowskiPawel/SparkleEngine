#include "SparkleLauncher/BuildWorkspaceOperations.h"

#include "Build/Toolchains/QtToolchainDiscovery.h"
#include "Build/Toolchains/ShaderCompilerSdkDiscovery.h"
#include "Build/Toolchains/WindowsToolchainDiscovery.h"
#include "Build/Toolchains/VulkanSdkDiscovery.h"
#include "Core/Public/Strings/StringUtils.h"
#include "SparkleLauncher/ToolResolver.h"

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static constexpr std::string_view kMinimumCMakeVersion = "3.30.0";
	static constexpr std::string_view kMinimumGitVersion = "2.25.0";

	static ToolchainItemStatus MakeToolStatus(std::string id, std::string displayName, bool bRequired, bool bFound, std::filesystem::path path, std::string detail)
	{
		ToolchainItemStatus status;
		status.Id = std::move(id);
		status.DisplayName = std::move(displayName);
		status.bRequired = bRequired;
		status.State = bFound ? ToolchainItemState::Found : (bRequired ? ToolchainItemState::Missing : ToolchainItemState::Warning);
		status.Path = std::move(path);
		status.Detail = std::move(detail);
		return status;
	}

	static std::filesystem::path AppendKnownToolStatus(BuildToolchainStatus& status, KnownTool tool, bool bRequired, std::string detail)
	{
		const ToolResolveResult resolvedTool = ResolveKnownTool(tool);

		status.Items.push_back(MakeToolStatus(
		    Strings::ToLowerCopy(ToString(tool)),
		    ToString(tool),
		    bRequired,
		    resolvedTool.bFound,
		    resolvedTool.Path,
		    resolvedTool.bFound ? std::move(detail) : resolvedTool.FailureReason));
		return resolvedTool.Path;
	}

	static bool AreRequiredToolsAvailable(const std::vector<ToolchainItemStatus>& items)
	{
		return std::none_of(items.begin(), items.end(), [](const ToolchainItemStatus& item) { return item.bRequired && item.State != ToolchainItemState::Found; });
	}

	BuildToolchainStatus DetectBuildToolchain()
	{
		BuildToolchainStatus status;
		status.CMakePath = AppendKnownToolStatus(status, KnownTool::CMake, true, "Minimum required version: " + std::string(kMinimumCMakeVersion));
		status.NinjaPath = AppendKnownToolStatus(status, KnownTool::Ninja, true, "Builds the configured Ninja Multi-Config targets.");
		status.GitPath = AppendKnownToolStatus(status, KnownTool::Git, true, "Minimum required version: " + std::string(kMinimumGitVersion));
		AppendKnownToolStatus(status, KnownTool::Rider, false, "Optional direct CMake IDE.");

		auto windows = DiscoverWindowsToolchain();
		status.ClangClPath = std::move(windows.ClangCl);
		status.LldLinkPath = std::move(windows.LldLink);
		status.ResourceCompilerPath = std::move(windows.ResourceCompiler);
		status.AssemblerPath = std::move(windows.Assembler);
		const bool bNativeEnvironmentReady = windows.EnvironmentProblem.empty();
		status.Items.push_back(MakeToolStatus(
		    "windowssdk",
		    "Windows x64 SDK and VC libraries",
		    true,
		    bNativeEnvironmentReady,
		    status.ResourceCompilerPath,
		    bNativeEnvironmentReady ? "x64 headers, libraries, resource compiler and assembler are available." : std::move(windows.EnvironmentProblem)));
		const bool bHaveClang = !status.ClangClPath.empty();
		status.Items.push_back(MakeToolStatus(
		    "clangcl",
		    "clang-cl",
		    true,
		    bHaveClang,
		    status.ClangClPath,
		    bHaveClang ? "Windows x64 C and C++ frontend." : "Install clang-cl or set SPARKLE_CLANG_CL_EXE to its executable."));
		if (bHaveClang)
		{
			const bool bHaveLld = !status.LldLinkPath.empty();
			status.Items.push_back(
			    MakeToolStatus("lldlink", "lld-link", true, bHaveLld, status.LldLinkPath, bHaveLld ? "Windows x64 linker." : "Install lld-link beside the selected clang-cl executable."));
		}

		const QtToolchainDiscovery qt = DiscoverQtToolchain();
		status.QtRootPath = qt.QtRootPath;

		status.Items.push_back(MakeToolStatus(
		    "qt-msvc",
		    "Qt 6 MSVC kit",
		    true,
		    qt.bFoundMsvcKit,
		    qt.bFoundMsvcKit ? qt.QtRootPath : (!qt.MingwCandidates.empty() ? qt.MingwCandidates.front() : std::filesystem::path()),
		    BuildQtToolchainStatusDetail(qt)));

		const ShaderCompilerSdkStatus shaderCompilerSdk = DetectShaderCompilerSdk();
		status.ShaderCompilerSdkRoot = shaderCompilerSdk.Root;

		status.Items.push_back(
		    MakeToolStatus("shader-compiler-sdk", "Shader compiler SDK (DXC + Slang bundle)", false, shaderCompilerSdk.bAvailable, shaderCompilerSdk.Root, shaderCompilerSdk.Detail));

		const VulkanSdkStatus vulkanSdk = DetectVulkanSdk();
		status.VulkanSdkRoot = vulkanSdk.Root;
		status.Items.push_back(MakeToolStatus("vulkan-sdk", "Vulkan SDK", false, vulkanSdk.bAvailable, vulkanSdk.Root, vulkanSdk.Detail));
		status.bConfigurePrerequisitesAvailable = shaderCompilerSdk.bAvailable && vulkanSdk.bAvailable;

		status.bRequiredToolsAvailable = AreRequiredToolsAvailable(status.Items);
		return status;
	}
}
