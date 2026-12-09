#include "Build/Toolchains/ShaderCompilerSdkDiscovery.h"

#include "Build/Toolchains/VulkanSdkDiscovery.h"
#include "Core/Public/Strings/StringUtils.h"

#include <array>
#include <filesystem>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace SparkleLauncher
{
	static constexpr auto shaderCompilerRequiredSdkFiles = std::to_array<std::string_view>(
	    {"Include/dxc/dxcapi.h", "Lib/dxcompiler.lib", "Bin/dxcompiler.dll", "Bin/dxc.exe", "Include/spirv-tools/libspirv.hpp", "Lib/SPIRV-Tools-shared.lib", "Bin/SPIRV-Tools-shared.dll"});

	std::span<const std::string_view> GetShaderCompilerRequiredSdkFiles() noexcept
	{
		return shaderCompilerRequiredSdkFiles;
	}

	ShaderCompilerSdkStatus DetectShaderCompilerSdk()
	{
		ShaderCompilerSdkStatus status;
		const std::optional<std::filesystem::path> sdkRoot = DetectInstalledVulkanSdkRoot();
		if (!sdkRoot.has_value())
		{
			status.Detail = "Vulkan SDK was not detected. Install it or define VULKAN_SDK so the enabled ShaderCompiler feature can "
			                "find DXC and SPIRV-Tools.";

			return status;
		}

		status.Root = sdkRoot->lexically_normal();

		std::vector<std::string> missingEntries;
		for (std::string_view relativePath : shaderCompilerRequiredSdkFiles)
		{
			std::error_code errorCode;
			if (!std::filesystem::is_regular_file(status.Root / relativePath, errorCode))
			{
				missingEntries.emplace_back(relativePath);
			}
		}

		if (missingEntries.empty())
		{
			status.bAvailable = true;
			status.Detail = "Using VULKAN_SDK root: " + status.Root.string();
			return status;
		}

		std::ostringstream detail;
		detail << "Detected Vulkan SDK root " << status.Root.string() << ", but the shader compiler runtime bundle is missing: " << Strings::Join(missingEntries, ", ") << ".";
		status.Detail = detail.str();
		return status;
	}
}
