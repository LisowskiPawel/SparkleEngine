#include "Build/CMakeWorkflowProcessRequests.h"

#include "Workspace/LauncherStatePaths.h"
#include "ToolOutputPaths.h"
#include "Core/Public/Strings/StringUtils.h"

namespace SparkleLauncher
{
	Process::ChildProcessRequest MakeCMakeConfigureRequest(const std::filesystem::path& workspaceRoot, const BuildToolchainStatus& toolchain, std::string_view operationId)
	{
		const SparkleTools::ToolOutputPaths outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		Process::ChildProcessRequest process;
		process.ExecutablePath = toolchain.CMakePath;
		process.WorkingDirectory = workspaceRoot;
		process.LogPath = ResolveLauncherOperationLogPath(workspaceRoot, operationId, "Configure.txt");
		const auto configurePath = [](std::string_view key, const std::filesystem::path& path)
		{
			return "-D" + std::string(key) + "=" + Strings::ToNarrow(path.generic_wstring());
		};
		process.Arguments = {
		    "--preset",
		    "workspace",
		    "-B",
		    Strings::ToNarrow(outputs.BuildRoot.wstring()),
		    configurePath("CMAKE_MAKE_PROGRAM", toolchain.NinjaPath),
		    configurePath("CMAKE_C_COMPILER", toolchain.ClangClPath),
		    configurePath("CMAKE_CXX_COMPILER", toolchain.ClangClPath),
		    configurePath("CMAKE_LINKER", toolchain.LldLinkPath),
		    configurePath("CMAKE_RC_COMPILER", toolchain.ResourceCompilerPath),
		    configurePath("CMAKE_ASM_MASM_COMPILER", toolchain.AssemblerPath),
		    configurePath("CMAKE_PREFIX_PATH", toolchain.QtRootPath),
		};
		if (outputs.BuildRoot != SparkleTools::ResolveToolOutputPaths(workspaceRoot, "").BuildRoot)
		{
			process.Arguments.push_back(configurePath("SPARKLE_ARTIFACT_VARIANT", outputs.BuildRoot.filename()));
		}
		if (!toolchain.GitPath.empty())
		{
			process.Arguments.push_back("-DGIT_EXECUTABLE=" + Strings::ToNarrow(toolchain.GitPath.generic_wstring()));
		}
		if (!toolchain.VulkanSdkRoot.empty())
		{
			process.Arguments.push_back("-DVulkan_INCLUDE_DIR=" + Strings::ToNarrow((toolchain.VulkanSdkRoot / "Include").generic_wstring()));
			process.Arguments.push_back("-DVulkan_LIBRARY=" + Strings::ToNarrow((toolchain.VulkanSdkRoot / "Lib" / "vulkan-1.lib").generic_wstring()));
			process.Environment.push_back({"VULKAN_SDK", Strings::ToNarrow(toolchain.VulkanSdkRoot.generic_wstring())});
			process.Environment.push_back({"VK_SDK_PATH", Strings::ToNarrow(toolchain.VulkanSdkRoot.generic_wstring())});
		}
		if (!toolchain.ShaderCompilerSdkRoot.empty())
		{
			const auto sdkRoot = Strings::ToNarrow(toolchain.ShaderCompilerSdkRoot.generic_wstring());
			for (const auto* sdk : {"DXC_SDK_ROOT", "SPIRV_TOOLS_SDK_ROOT"})
			{
				process.Arguments.push_back(std::string("-D") + sdk + "=" + sdkRoot);
			}
		}
		process.Arguments.push_back("-Wno-dev");
		return process;
	}

	Process::ChildProcessRequest MakeCMakeBuildRequest(
	    const std::filesystem::path& workspaceRoot,
	    const BuildToolchainStatus& toolchain,
	    std::string_view operationId,
	    std::string_view profileName,
	    const std::vector<std::string>& targets,
	    std::string_view logFileName)
	{
		const SparkleTools::ToolOutputPaths outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		Process::ChildProcessRequest process;
		process.ExecutablePath = toolchain.CMakePath;
		process.WorkingDirectory = workspaceRoot;
		process.LogPath = ResolveLauncherOperationLogPath(workspaceRoot, operationId, logFileName);
		process.Arguments = {"--build", Strings::ToNarrow(outputs.BuildRoot.wstring()), "--config", std::string(profileName), "--target"};
		process.Arguments.insert(process.Arguments.end(), targets.begin(), targets.end());
		process.Arguments.insert(process.Arguments.end(), {"--parallel", "16"});
		return process;
	}

}
