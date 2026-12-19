#include "Startup/ApplicationGraphicsLaunch.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Process/CommandLineUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
  #include "ExternalCapture/ExternalCaptureStartupPolicy.h"
#endif

#include <algorithm>
#include <span>
#include <string>
#include <string_view>

namespace ApplicationGraphicsLaunch
{
	ERhiBackendApi ParseSelection(std::string_view value) noexcept
	{
		ERhiBackendApi api = ERhiBackendApi::Unknown;
		TryParseRhiBackendApi(value, api);
		return api;
	}

	bool TryResolveCommandLineSelection(std::span<const std::string> arguments, ERhiBackendApi& api) noexcept
	{
		for (std::size_t index = 0; index < arguments.size(); ++index)
		{
			const std::string_view argument = arguments[index];
			const auto separator = argument.find('=');
			const auto name = argument.substr(0, separator);

			const bool bLegacyApiOption = Strings::EqualsIgnoreCase(name, "--renderer") || Strings::EqualsIgnoreCase(name, "--rhi");
			const bool bGraphicsApiOption = bLegacyApiOption || Strings::EqualsIgnoreCase(name, "--graphics-api");
			if (bGraphicsApiOption)
			{
				const std::string_view nextArgument = index + 1 < arguments.size() ? std::string_view(arguments[index + 1]) : std::string_view{};
				const auto value = separator == std::string_view::npos ? nextArgument : argument.substr(separator + 1);
				api = ParseSelection(value);
				return true;
			}
		}
		return false;
	}
}

RendererGraphicsLaunch ResolveApplicationGraphicsLaunch()
{
	ERhiBackendApi api = ResolveBuildDefaultRhiBackendApi();
	std::string configuredBackend;
	if (Environment::TryGetVariable("SPARKLE_RHI_BACKEND", configuredBackend))
	{
		api = ApplicationGraphicsLaunch::ParseSelection(configuredBackend);
	}

	const auto processArguments = CommandLine::ReadProcessArguments();
	const auto options = std::span(processArguments).subspan(1);
	ApplicationGraphicsLaunch::TryResolveCommandLineSelection(options, api);
	if (api == ERhiBackendApi::Unknown)
	{
		throw Diagnostics::Error("Invalid graphics backend selection. Use D3D12 or Vulkan with SPARKLE_RHI_BACKEND or --graphics-api.");
	}
	const bool bGpuCrashDebugging = std::ranges::find(options, "-gpucrashdebugging") != options.end();
	RendererGraphicsLaunch launch{.BackendApi = api, .bGpuCrashDebugging = bGpuCrashDebugging};
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	launch.CaptureProvider = ResolveExternalCaptureStartupProvider(options);
#endif
	return launch;
}
