// Where host tools find and place build products of a workspace.

#include "Workspace/Public/ToolOutputPaths.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace SparkleTools
{
	std::filesystem::path ShowcaseDirectory(const std::filesystem::path& layoutRoot)
	{
		const auto showcaseDirectory = layoutRoot / "Projects" / kShowcaseName;
		return showcaseDirectory;
	}

	std::filesystem::path ShowcaseCookedDirectory(const std::filesystem::path& productRoot)
	{
		const auto showcaseCookedDirectory = ShowcaseDirectory(productRoot) / "Cooked";
		return showcaseCookedDirectory;
	}

	void InitializeShowcasePaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		const auto project = ShowcaseDirectory(workspaceRoot);
		const auto cooked = cookedRoot.empty() ? ShowcaseCookedDirectory(ResolveToolOutputPaths(workspaceRoot).ProductRoot) : cookedRoot;
		Filesystem::InitializeContentPaths(workspaceRoot, project, cooked);
	}

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot)
	{
		auto toolOutputPaths = ResolveToolOutputPaths(workspaceRoot, SPARKLE_ARTIFACT_VARIANT_NAME);
		return toolOutputPaths;
	}

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot, std::string_view variant)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(workspaceRoot);
		const std::filesystem::path canonicalBuildRoot = normalizedRoot / "build";
		const auto buildRoot = variant.empty() ? canonicalBuildRoot : canonicalBuildRoot / "variants" / variant;

		const auto artifacts = normalizedRoot / "artifacts";
		const auto artifactRoot = Paths::Normalize(variant.empty() ? artifacts : artifacts / variant);

		ToolOutputPaths toolOutputPaths = {.BuildRoot = buildRoot, .Variant = std::string(variant), .ProductRoot = artifactRoot / "dev"};
		return toolOutputPaths;
	}

	std::filesystem::path ToolOutputPaths::ToolBinaryDirectory(std::string_view toolName, std::string_view profileName) const
	{
		const auto toolBinaryDirectory = ProductRoot / "Tools" / toolName / "Binaries" / profileName;
		return toolBinaryDirectory;
	}

	std::filesystem::path ToolOutputPaths::ToolScratchDirectory(std::string_view toolName, std::string_view profileName) const
	{
		const auto toolScratchDirectory = BuildRoot / "private" / "tools" / toolName / profileName;
		return toolScratchDirectory;
	}

	std::filesystem::path ToolOutputPaths::ShowcaseBinaryDirectory(std::string_view profileName) const
	{
		const auto showcaseBinaryDirectory = ShowcaseDirectory(ProductRoot) / "Binaries" / profileName;
		return showcaseBinaryDirectory;
	}
}
