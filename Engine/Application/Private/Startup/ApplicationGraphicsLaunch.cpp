#include "PCH.h"

#include "Startup/ApplicationGraphicsLaunch.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Process/CommandLineUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
  #include "ExternalCapture/ExternalCaptureStartupPolicy.h"
#endif

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_applicationGraphicsLogger, "Application.Graphics");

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

			if (Strings::EqualsIgnoreCase(name, "--renderer") || Strings::EqualsIgnoreCase(name, "--rhi") || Strings::EqualsIgnoreCase(name, "--graphics-api"))
			{
				const std::string_view nextArgument = index + 1 < arguments.size() ? std::string_view(arguments[index + 1]) : std::string_view{};
				const auto value = separator == std::string_view::npos ? nextArgument : argument.substr(separator + 1);
				api = ParseSelection(value);
				return true;
			}
		}
		return false;
	}

	RhiGpuCrashLaunch ParseGpuCrashOptions(std::span<const std::string> arguments)
	{
		std::string_view mode;
		std::string_view shaderExport;

		for (std::size_t index = 0; index < arguments.size(); ++index)
		{
			const std::string_view argument = arguments[index];
			const auto separator = argument.find('=');
			const auto name = argument.substr(0, separator);

			std::string_view* option = nullptr;
			if (name == "--gpu-crash-debugging")
			{
				option = &mode;
			}
			else if (name == "--shader-export")
			{
				option = &shaderExport;
			}
			else
			{
				continue;
			}

			std::string_view value;
			if (separator != std::string_view::npos)
			{
				value = argument.substr(separator + 1);
			}
			else if (++index < arguments.size())
			{
				value = arguments[index];
			}

			if (!option->empty() || value.empty() || value.starts_with("--"))
			{
				throw Diagnostics::Error("GPU crash options require one nonempty value each.");
			}
			*option = value;
		}

		if (mode == "aftermath")
		{
			return {.Mode = RhiGpuCrashMode::Aftermath, .ShaderExport = Strings::ToWide(shaderExport)};
		}
		if (!mode.empty() && mode != "off")
		{
			throw Diagnostics::Error("Use --gpu-crash-debugging off|aftermath.");
		}
		if (!shaderExport.empty())
		{
			throw Diagnostics::Error("--shader-export requires --gpu-crash-debugging aftermath.");
		}
		return {};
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
		Diagnostics::Fatal(g_applicationGraphicsLogger, __FILE__, __LINE__, "Invalid graphics backend selection. Use D3D12 or Vulkan with SPARKLE_RHI_BACKEND or --graphics-api.");
	}
	RendererGraphicsLaunch launch{.BackendApi = api, .GpuCrash = ApplicationGraphicsLaunch::ParseGpuCrashOptions(options)};
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	launch.CaptureProvider = ResolveExternalCaptureStartupProvider(options);
#endif
	return launch;
}
