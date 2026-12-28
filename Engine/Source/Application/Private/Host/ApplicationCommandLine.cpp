// The product command line: startup console variable overrides and the graphics selection.

#include "Host/ApplicationCommandLine.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendApi.h"
#if !SPARKLE_BUILD_SHIPPING
  #include "Core/Public/Console/ConsoleVariableControl.h"
  #include "Core/Public/Diagnostics/Logger.h"
#endif

#include <CLI/CLI.hpp>
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#if !SPARKLE_BUILD_SHIPPING
SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogApplicationCVars, "Application.CVars");

static void ApplyStartupCVar(const std::string& assignment)
{
	std::string_view key;
	std::string_view value;
	const bool bTrySplitKeyValue = Strings::TrySplitKeyValue(assignment, '=', key, value);
	if (!bTrySplitKeyValue)
	{
		SPDLOG_LOGGER_WARN(LogApplicationCVars, "Startup CVar override expects name=value: {}", assignment);
		return;
	}

	const ConsoleVariableControlRequest request{.Operation = ConsoleVariableControlOperation::Set, .Entries = {{std::string(key), std::string(value)}}};
	const ConsoleVariableControlResult result = ExecuteConsoleVariableControl(request);
	const bool bErrorEmpty = result.Error.empty();
	if (!bErrorEmpty)
	{
		SPDLOG_LOGGER_WARN(LogApplicationCVars, "Startup CVar override: {}", result.Error);
	}
}
#endif

#if SPARKLE_WITH_EXTERNAL_CAPTURE
static ExternalCaptureProvider ParseCaptureProvider(const std::string& argument)
{
	for (const ExternalCaptureTool& tool : ExternalCaptureTools)
	{
		const bool bEqualsIgnoreCase = Strings::EqualsIgnoreCase(tool.Argument, argument);
		if (bEqualsIgnoreCase)
		{
			return tool.Provider;
		}
	}

	throw Diagnostics::Error("Use --capture-provider with none, pix, renderdoc or nsight.");
}
#endif

RendererGraphicsLaunch ApplyApplicationCommandLine()
{
	std::string backend;

	CLI::App options;
	options.set_help_flag();
	options.allow_extras();
	const CLI::Option* backendOption = options.add_option("--graphics-api", backend)->ignore_case()->take_first();

#if !SPARKLE_BUILD_SHIPPING
	options.add_option_function<std::string>("--cvar", ApplyStartupCVar)->ignore_case()->trigger_on_parse();
#endif
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	std::string captureProvider;
	options.add_option("--capture-provider", captureProvider)->ignore_case();
#endif

	// CLI11 reads the native UTF-16 command line, whichever main signature the host uses.
	char** nativeArguments = options.ensure_utf8(nullptr);
	std::vector<std::string> arguments(nativeArguments + 1, nativeArguments + __argc);
	const bool bGpuCrashDebugging = std::ranges::find(arguments, "-gpucrashdebugging") != arguments.end();
	std::ranges::reverse(arguments);
	options.parse(arguments);

	RendererGraphicsLaunch launch{.BackendApi = ResolveBuildDefaultRhiBackendApi(), .bGpuCrashDebugging = bGpuCrashDebugging};
	const bool bHasBackend = backendOption->count() != 0 || Environment::TryGetVariable("SPARKLE_RHI_BACKEND", backend);
	const bool bInvalidBackend = bHasBackend && !TryParseRhiBackendApi(backend, launch.BackendApi);
	if (bInvalidBackend)
	{
		throw Diagnostics::Error("Invalid graphics backend selection. Use D3D12 or Vulkan with SPARKLE_RHI_BACKEND or --graphics-api.");
	}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bCaptureProviderEmpty = captureProvider.empty();
	if (!bCaptureProviderEmpty)
	{
		launch.CaptureProvider = ParseCaptureProvider(captureProvider);
	}
#endif

	return launch;
}
