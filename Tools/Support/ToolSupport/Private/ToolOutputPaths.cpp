// Where host tools find and place build products of a workspace.

#include "ToolSupport/Public/ToolOutputPaths.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace SparkleTools
{
	std::filesystem::path ShowcaseDirectory(const std::filesystem::path& layoutRoot)
	{
		return layoutRoot / "Projects" / kShowcaseName;
	}

	std::filesystem::path ShowcaseCookedDirectory(const std::filesystem::path& productRoot)
	{
		return ShowcaseDirectory(productRoot) / "Cooked";
	}

	void InitializeShowcasePaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		const auto project = ShowcaseDirectory(workspaceRoot);
		const auto cooked = cookedRoot.empty() ? ShowcaseCookedDirectory(ResolveToolOutputPaths(workspaceRoot).ProductRoot) : cookedRoot;
		Filesystem::InitializeContentPaths(workspaceRoot, project, cooked);
	}

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot)
	{
		return ResolveToolOutputPaths(workspaceRoot, SPARKLE_ARTIFACT_VARIANT_NAME);
	}

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot, std::string_view variant)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(workspaceRoot);
		const std::filesystem::path canonicalBuildRoot = normalizedRoot / "build";
		const auto buildRoot = variant.empty() ? canonicalBuildRoot : canonicalBuildRoot / "variants" / variant;
		const auto artifacts = normalizedRoot / "artifacts";
		const auto artifactRoot = Paths::Normalize(variant.empty() ? artifacts : artifacts / variant);
		return {.BuildRoot = buildRoot, .ArtifactRoot = artifactRoot, .ProductRoot = artifactRoot / "dev"};
	}

	std::filesystem::path ToolOutputPaths::ToolBinaryDirectory(std::string_view toolName, std::string_view profileName) const
	{
		return ProductRoot / "Tools" / toolName / "Binaries" / profileName;
	}

	std::filesystem::path ToolOutputPaths::ToolScratchDirectory(std::string_view toolName, std::string_view profileName) const
	{
		return BuildRoot / "private" / "tools" / toolName / profileName;
	}

	std::filesystem::path ToolOutputPaths::ShowcaseBinaryDirectory(std::string_view profileName) const
	{
		return ShowcaseDirectory(ProductRoot) / "Binaries" / profileName;
	}
}
