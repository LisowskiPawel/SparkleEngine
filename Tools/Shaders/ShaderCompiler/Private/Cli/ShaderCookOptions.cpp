#include "Cli/ShaderCookOptions.h"

#include "Cooking/ShaderCookSettings.h"

#include <CLI/CLI.hpp>

#include <map>
#include <string>

static std::map<std::string, ShaderTarget> GetNamedTargets()
{
	std::map<std::string, ShaderTarget> targets;
	for (std::uint16_t value = 0; value <= static_cast<std::uint16_t>(ShaderTarget::SpirV16); ++value)
	{
		const auto target = static_cast<ShaderTarget>(value);
		targets.emplace(GetShaderTargetName(target), target);
	}
	return targets;
}

void ConfigureShaderCookOptions(CLI::App& cook, ShaderCookSettings& settings)
{
	cook.option_defaults()->group("Selection");
	auto* shaderId = cook.add_option("--shader-id", settings.shaderId, "Cook one registered shader entry by shader ID.");
	cook.add_option("--changed", settings.changedVirtualPaths, "Cook shaders that reach a changed virtual source; repeat for each path.")
	    ->type_name("VIRTUAL-PATH")
	    ->allow_extra_args(false)
	    ->excludes(shaderId);

	cook.option_defaults()->group("Cook options")->always_capture_default();
	cook.add_option("--target", settings.targets, "Codegen target; repeat to select targets instead of DxilSm66 and SpirV16.")
	    ->transform(CLI::CheckedTransformer(GetNamedTargets()))
	    ->allow_extra_args(false)
	    ->default_str("");
	cook.add_option("--parallel-compiles", settings.maximumParallelCompiles, "Bound concurrent compiler sessions; use 1 as the serial oracle.")->check(CLI::Range(1, 8));
	cook.add_flag("--debug-info", settings.bEnableDebugInfo, "Export exact runtime code, full debug data, and private source to Cooked/ShaderSymbols next to the runtime shaders.");
	cook.add_flag("!--disable-optimizations", settings.bEnableOptimizations, "Build shaders without backend optimization passes.");
	cook.add_option("--warnings-as-errors", settings.bTreatWarningsAsErrors, "Treat shader warnings as hard errors; on/true or off/false.");
	cook.add_option("--strip-debug", settings.bStripDebugInfo, "Strip embedded debug info from final runtime binaries when supported; on/true or off/false.");
}
