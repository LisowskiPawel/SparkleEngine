// The cook tool's external inputs: turns what the user and the environment ask for into cook settings and output locations.

#include "Cli/ShaderCookOptions.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Workspace/Public/ToolOutputPaths.h"

#include <CLI/CLI.hpp>

#include <map>
#include <string>

static constexpr int kExitCodeUsage = 1;

static std::map<std::string, ShaderTarget> GetNamedTargets()
{
	std::map<std::string, ShaderTarget> targets;
	for (std::uint16_t value = 0; value <= static_cast<std::uint16_t>(ShaderTarget::SpirV16); ++value)
	{
		const auto target = static_cast<ShaderTarget>(value);
		const auto shaderTargetName = GetShaderTargetName(target);
		targets.emplace(shaderTargetName, target);
	}

	return targets;
}

static void ConfigureShaderCookOptions(CLI::App& cook, ShaderCookSettings& settings)
{
	cook.option_defaults()->group("Selection");
	auto* shaderId = cook.add_option("--shader-id", settings.ShaderId, "Cook one registered shader entry by shader ID.");
	cook.add_option("--changed", settings.ChangedVirtualPaths, "Cook shaders that reach a changed virtual source; repeat for each path.")
		->type_name("VIRTUAL-PATH")
		->allow_extra_args(false)
		->excludes(shaderId);

	cook.option_defaults()->group("Cook options")->always_capture_default();
	const auto namedTargets = GetNamedTargets();
	cook.add_option("--target", settings.Targets, "Codegen target; repeat to select targets instead of DxilSm66 and SpirV16.")
		->transform(CLI::CheckedTransformer(namedTargets))
		->allow_extra_args(false)
		->default_str("");

	cook.add_option("--parallel-compiles", settings.MaximumParallelCompiles, "Bound concurrent compiler sessions; use 1 as the serial oracle.")->check(CLI::Range(1, 8));
	cook.add_flag("--debug-info", settings.bEnableDebugInfo, "Export exact runtime code, full debug data, and private source to Cooked/ShaderSymbols next to the runtime shaders.");
	cook.add_flag("!--disable-optimizations", settings.bEnableOptimizations, "Build shaders without backend optimization passes.");
	cook.add_option("--warnings-as-errors", settings.bTreatWarningsAsErrors, "Treat shader warnings as hard errors; on/true or off/false.");
	cook.add_option("--strip-debug", settings.bStripDebugInfo, "Strip embedded debug info from final runtime binaries when supported; on/true or off/false.");
}

std::optional<int> ParseShaderCookOptions(int argc, char** argv, ShaderCookSettings& settings)
{
	CLI::App app("Cook typed shader registrations and export shader debug data.", "ShaderCompiler");
	app.set_help_flag("-?,-h,--help", "Show help and exit.");
	app.require_subcommand(1, 1);

	CLI::App& cook = *app.add_subcommand("cook", "Compile typed shader registrations into GlobalShaderMap.smap and CookedShaderLibrary.slib.");
	ConfigureShaderCookOptions(cook, settings);

	try
	{
		const auto arguments = app.ensure_utf8(argv);
		app.parse(argc, arguments);
		return std::nullopt;
	}
	catch (const CLI::ParseError& result)
	{
		const auto shaderCookOptions = app.exit(result) == 0 ? 0 : kExitCodeUsage;
		return shaderCookOptions;
	}
}

void InitializeShaderCookPaths()
{
	std::string cookedRoot;
	Environment::TryGetVariable("SPARKLE_SHADER_COOKED_ROOT", cookedRoot);

	const std::filesystem::path workspaceRoot = Filesystem::ResolveWorkspaceRootPath();
	const std::wstring cookedRootWide = Strings::ToWide(cookedRoot);
	SparkleTools::InitializeShowcasePaths(workspaceRoot, cookedRootWide);
}
