#pragma once

#include <filesystem>
#include <string_view>

namespace SparkleTools
{
	inline constexpr std::string_view kShowcaseName = "Showcase";

	std::filesystem::path ShowcaseDirectory(const std::filesystem::path& layoutRoot);
	std::filesystem::path ShowcaseCookedDirectory(const std::filesystem::path& productRoot);
	void InitializeShowcasePaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot = {});

	struct ToolTargetOutputPaths final
	{
		std::filesystem::path BinaryDirectory;
		std::filesystem::path LibraryDirectory;
		std::filesystem::path SymbolDirectory;
	};

	struct ToolOutputPaths final
	{
		std::filesystem::path BuildRoot;
		std::filesystem::path DependencyCacheRoot;
		std::filesystem::path ArtifactRoot;
		std::filesystem::path ProductRoot;
		std::filesystem::path DiagnosticsRoot;
		std::filesystem::path SymbolsRoot;

		ToolTargetOutputPaths ToolTargetOutputs(std::string_view toolName, std::string_view profileName) const;
		std::filesystem::path ToolScratchDirectory(std::string_view toolName, std::string_view profileName) const;
		std::filesystem::path LauncherBuildDirectory() const;
		ToolTargetOutputPaths ShowcaseTargetOutputs(std::string_view productRole, std::string_view profileName) const;
	};

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot);
	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot, std::string_view variant);
	std::filesystem::path ThirdPartyBuildDirectory(const std::filesystem::path& buildDirectory);
	std::filesystem::path ShaderDependencyManifestPath(const std::filesystem::path& cookedShaderRoot);
}
