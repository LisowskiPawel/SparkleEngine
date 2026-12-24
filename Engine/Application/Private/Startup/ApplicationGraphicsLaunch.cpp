#include "Startup/ApplicationGraphicsLaunch.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Process/CommandLineUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#if !SPARKLE_BUILD_SHIPPING
  #include "Core/Public/Console/CVarControl.h"
  #include "Core/Public/Console/CVarRegistry.h"
  #include "Core/Public/Diagnostics/Logger.h"
#endif

#include <CLI/CLI.hpp>
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

#if !SPARKLE_BUILD_SHIPPING
SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogApplicationCVars, "Application.CVars");

static void ApplyStartupCVar(const std::string& assignment)
{
	std::string_view key;
	std::string_view value;
	const bool bAssignment = Strings::TrySplitKeyValue(assignment, '=', key, value);
	const bool bEmptyField = key.empty() || value.empty();
	if (!bAssignment || bEmptyField)
	{
		return;
	}
	CVarControlRequest request{.Operation = CVarControlOperation::Set, .Entries = {{std::string(key), std::string(value)}}};
	const auto result = ExecuteCVarControl(ConsoleVariableRegistry::Get(), std::move(request));
	if (!result.Error.empty())
	{
		SPDLOG_LOGGER_WARN(LogApplicationCVars, "Startup CVar override: {}", result.Error);
	}
}
#endif

RendererGraphicsLaunch ResolveApplicationGraphicsLaunch()
{
	RendererGraphicsLaunch launch{.BackendApi = ResolveBuildDefaultRhiBackendApi()};
	std::string backend;
	CLI::App options;
	options.set_help_flag();
	options.allow_extras();
	const auto* api = options.add_option("--graphics-api", backend)->ignore_case()->take_first();
#if !SPARKLE_BUILD_SHIPPING
	options.add_option_function<std::string>("--cvar", ApplyStartupCVar)->ignore_case()->trigger_on_parse();
#endif
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	options
	    .add_option_function<std::string>(
	        "--capture-provider",
	        [&launch](const std::string& provider)
	        {
		        const auto* tool = std::ranges::find_if(ExternalCaptureTools, [&provider](const ExternalCaptureTool& entry) { return Strings::EqualsIgnoreCase(entry.Argument, provider); });
		        if (tool == std::end(ExternalCaptureTools))
		        {
			        throw Diagnostics::Error("Use --capture-provider with none, pix or renderdoc. Start the Editor from Nsight Graphics for Nsight capture.");
		        }
		        launch.CaptureProvider = tool->Provider;
	        })
	    ->ignore_case();
#endif

	auto arguments = CommandLine::ReadProcessArguments();
	arguments.erase(arguments.begin());
	launch.bGpuCrashDebugging = std::ranges::find(arguments, "-gpucrashdebugging") != arguments.end();
	std::ranges::reverse(arguments);
	options.parse(arguments);

	const bool bHasBackend = api->count() != 0 || Environment::TryGetVariable("SPARKLE_RHI_BACKEND", backend);
	if (bHasBackend && !TryParseRhiBackendApi(backend, launch.BackendApi))
	{
		throw Diagnostics::Error("Invalid graphics backend selection. Use D3D12 or Vulkan with SPARKLE_RHI_BACKEND or --graphics-api.");
	}
	return launch;
}
