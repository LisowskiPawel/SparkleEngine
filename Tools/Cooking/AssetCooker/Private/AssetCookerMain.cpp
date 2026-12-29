// The asset cooker: cooks the selected Showcase scenes and textures.

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "AssetCookStages.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "CookExecution/Public/CookConsole.h"
#include "Workspace/Public/ToolOutputPaths.h"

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
	std::optional<std::filesystem::path> workspaceRoot;
	const bool bRequestedRootEmpty = requestedRoot.empty();
	if (!bRequestedRootEmpty)
	{
		const auto requestedPath = Strings::ToWide(requestedRoot);
		workspaceRoot = Filesystem::FindWorkspaceRoot(requestedPath);
	}

	const bool bHasWorkspaceRoot = static_cast<bool>(workspaceRoot);
	if (!bHasWorkspaceRoot)
	{
		const std::string message = std::format("Sparkle workspace marker was not found from '{}'. Pass --root with a Sparkle workspace.", requestedRoot);
		throw Diagnostics::Error(message);
	}

	SparkleTools::InitializeShowcasePaths(*workspaceRoot);
	const ShowcaseCookPlan plan = BuildShowcaseCookPlan();
	const std::filesystem::path cache = SparkleTools::ResolveToolOutputPaths(*workspaceRoot).ToolScratchDirectory("AssetCooker", toolProfile);

	if (bTextures)
	{
		CookTextures(plan, cache);
	}
	else
	{
		CookSceneAssets(plan, cache);
	}
}

int main(int argc, char** argv)
{
	std::string toolProfile;
	std::string workspaceRoot;

	CLI::App app("Cook selected Showcase content.", "AssetCooker");
	app.require_subcommand(1, 1);
	app.footer("Run CookContent.bat from the repository root to prepare shaders, textures and scene assets.");

	CLI::App& assets = *app.add_subcommand("cook-assets", "Cook Showcase scenes, meshes and materials.");
	CLI::App& textures = *app.add_subcommand("cook-textures", "Cook Showcase textures.");
	ConfigureCookOptions(assets, toolProfile, workspaceRoot);
	ConfigureCookOptions(textures, toolProfile, workspaceRoot);

	try
	{
		const auto arguments = app.ensure_utf8(argv);
		app.parse(argc, arguments);

		const bool bTexturesRequested = textures.parsed();
		CookShowcaseContent(workspaceRoot, toolProfile, bTexturesRequested);
		return 0;
	}
	catch (const CLI::ParseError& error)
	{
		const int resolvedMain = app.exit(error);
		return resolvedMain;
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		CookConsole::Error(reason);
		return 1;
	}
}
