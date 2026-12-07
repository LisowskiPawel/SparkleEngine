#include "Build/Toolchains/WindowsToolchainDiscovery.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Strings/StringUtils.h"
#include "SparkleLauncher/ToolResolver.h"

#include <algorithm>
#include <array>
#include <system_error>

namespace SparkleLauncher
{
	static bool IsRegularFile(const std::filesystem::path& path)
	{
		std::error_code error;
		return std::filesystem::is_regular_file(path, error);
	}

	static std::filesystem::path EnvironmentPath(const char* name)
	{
		std::string value;
		return Environment::TryGetVariable(name, value) ? std::filesystem::path(Strings::ToWide(value)) : std::filesystem::path{};
	}

	static std::string CheckNativeEnvironment(WindowsToolchain& tools)
	{
		const auto sdkRoot = EnvironmentPath("WindowsSdkDir");
		const auto sdkVersion = EnvironmentPath("WindowsSDKVersion");
		const auto vcRoot = EnvironmentPath("VCToolsInstallDir");
		const auto ucrtRoot = EnvironmentPath("UniversalCRTSdkDir");
		const auto ucrtVersion = EnvironmentPath("UCRTVersion");
		const auto redistRoot = EnvironmentPath("VCToolsRedistDir");
		std::string includePaths;
		std::string libraryPaths;
		if (!Environment::TryGetVariable("INCLUDE", includePaths) || includePaths.empty() || !Environment::TryGetVariable("LIB", libraryPaths) || libraryPaths.empty() || sdkRoot.empty()
		    || sdkVersion.empty() || vcRoot.empty() || ucrtRoot.empty() || ucrtVersion.empty() || redistRoot.empty())
		{
			return "Start Launcher with an initialized x64 Windows SDK, Microsoft C++ libraries and CRT redistributable environment.";
		}

		tools.ResourceCompiler = sdkRoot / "bin" / sdkVersion / "x64/rc.exe";
		tools.Assembler = vcRoot / "bin/Hostx64/x64/ml64.exe";

		const std::array requiredFiles{
		    tools.ResourceCompiler,
		    tools.Assembler,
		    vcRoot / "include/yvals_core.h",
		    vcRoot / "lib/x64/msvcprt.lib",
		    sdkRoot / "Include" / sdkVersion / "um/Windows.h",
		    sdkRoot / "Lib" / sdkVersion / "um/x64/kernel32.lib",
		    ucrtRoot / "Lib" / ucrtVersion / "ucrt/x64/ucrt.lib"};
		const auto missing = std::ranges::find_if_not(requiredFiles, IsRegularFile);
		return missing == requiredFiles.end() ? std::string{} : "The initialized x64 SDK or VC toolset is missing " + Strings::ToNarrow(missing->wstring());
	}

	WindowsToolchain DiscoverWindowsToolchain()
	{
		WindowsToolchain tools;
		tools.ClangCl = EnvironmentPath("SPARKLE_CLANG_CL_EXE");
		if (tools.ClangCl.empty())
		{
			tools.ClangCl = FindExecutableOnPath("clang-cl.exe").value_or(std::filesystem::path{});
		}
		if (IsRegularFile(tools.ClangCl))
		{
			tools.LldLink = tools.ClangCl.parent_path() / "lld-link.exe";
			if (!IsRegularFile(tools.LldLink))
			{
				tools.LldLink.clear();
			}
		}
		else
		{
			tools.ClangCl.clear();
		}
		tools.EnvironmentProblem = CheckNativeEnvironment(tools);
		return tools;
	}
}
