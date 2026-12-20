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
#include <optional>
#include <span>
#include <string>
#include <string_view>

static std::optional<std::string_view> FindBackendOption(std::span<const std::string> arguments) noexcept
{
	for (std::size_t index = 0; index < arguments.size(); ++index)
	{
		const std::string_view argument = arguments[index];
		const auto separator = argument.find('=');
		const auto name = argument.substr(0, separator);
		const bool bAlias = Strings::EqualsIgnoreCase(name, "--renderer") || Strings::EqualsIgnoreCase(name, "--rhi");
		if (bAlias || Strings::EqualsIgnoreCase(name, "--graphics-api"))
		{
			if (separator != std::string_view::npos)
			{
				return argument.substr(separator + 1);
			}
			return index + 1 < arguments.size() ? std::string_view(arguments[index + 1]) : std::string_view{};
		}
	}
	return std::nullopt;
}

RendererGraphicsLaunch ResolveApplicationGraphicsLaunch()
{
	const auto processArguments = CommandLine::ReadProcessArguments();
	const auto options = std::span(processArguments).subspan(1);
	std::string environmentBackend;
	auto selection = FindBackendOption(options);
	if (!selection && Environment::TryGetVariable("SPARKLE_RHI_BACKEND", environmentBackend))
	{
		selection = environmentBackend;
	}

	auto api = ResolveBuildDefaultRhiBackendApi();
	if (selection && !TryParseRhiBackendApi(*selection, api))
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
