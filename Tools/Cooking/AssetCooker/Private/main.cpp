#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Cooking/AssetCookStages.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

#include <CLI/CLI.hpp>

#include <exception>
#include <format>
#include <string>

static void ConfigureCookOptions(CLI::App& command, std::string& toolProfile, std::string& workspaceRoot)
{
	command.add_option("--profile", toolProfile, "Editor tool profile.")->check(CLI::IsMember({"DebugEditor", "DevelopmentEditor", "ShippingEditor"}))->required();
	command.add_option("--root", workspaceRoot, "Sparkle workspace directory containing .sparkle.")->type_name("PATH")->required();
}

static void CookShowcaseContent(const std::string& requestedRoot, const std::string& toolProfile, bool bTextures)
{
	const auto workspaceRoot = requestedRoot.empty() ? std::nullopt : Filesystem::FindWorkspaceRoot(Strings::ToWide(requestedRoot));
	if (!workspaceRoot)
	{
		throw Diagnostics::Error(std::format("Sparkle workspace marker was not found from '{}'. Pass --root with a Sparkle workspace.", requestedRoot));
	}

	SparkleTools::InitializeShowcasePaths(*workspaceRoot);
	const auto plan = BuildShowcaseCookPlan(Filesystem::GetProjectPath(), CookObservationTime());
	const auto tools = SparkleTools::ResolveToolOutputPaths(*workspaceRoot);
	const auto scratch = tools.ToolScratchDirectory("AssetCooker", toolProfile);
	if (bTextures)
	{
		CookTextures(plan, scratch, tools.ToolBinaryDirectory("TextureCooker", toolProfile) / "TextureCooker.exe");
	}
	else
	{
		CookSceneAssets(plan, scratch);
	}
}

static int RunAssetCooker(int argc, char** argv)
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
		CookShowcaseContent(workspaceRoot, toolProfile, textures.parsed());
		return 0;
	}
	catch (const CLI::ParseError& error)
	{
		return app.exit(error);
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return 1;
	}
}

int main()
{
	return SparkleTools::RunToolMain(RunAssetCooker);
}
