#include "AssetCookerCli.h"

#include "Api/CookShowcaseContent.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"

#include <CLI/CLI.hpp>

#include <string>
#include <utility>

static void ConfigureCookOptions(CLI::App& command, std::string& toolProfile, std::string& workspaceRoot)
{
	command.add_option("--profile", toolProfile, "Editor tool profile.")->check(CLI::IsMember({"DebugEditor", "DevelopmentEditor", "ShippingEditor"}))->required();
	command.add_option("--root", workspaceRoot, "Sparkle workspace directory containing .sparkle.")->type_name("PATH")->required();
}

int RunAssetCooker(int argc, char** argv)
{
	std::string toolProfile;
	std::string workspaceRoot;
	CLI::App app("Cook selected Showcase content.", "AssetCooker");
	app.require_subcommand(1, 1);
	app.footer("Use Projects/Showcase/CookContent.bat to prepare shaders, textures and scene assets.");

	CLI::App& assets = *app.add_subcommand("cook-assets", "Cook Showcase scenes, meshes and materials.");
	CLI::App& textures = *app.add_subcommand("cook-textures", "Cook Showcase textures.");
	ConfigureCookOptions(assets, toolProfile, workspaceRoot);
	ConfigureCookOptions(textures, toolProfile, workspaceRoot);

	try
	{
		app.parse(argc, argv);
	}
	catch (const CLI::ParseError& error)
	{
		return app.exit(error);
	}

	const AssetCookerRequest request{
	    .scope = assets.parsed() ? AssetCookScope::SceneAssets : AssetCookScope::Textures,
	    .workspaceRoot = Strings::ToWide(workspaceRoot),
	    .toolProfile = std::move(toolProfile)};
	const AssetCookerResult result = CookShowcaseContent(request);
	if (!result.error.empty())
	{
		ToolConsole::Error(result.error);
	}
	return result.exitCode;
}
