#pragma once

#include <filesystem>
#include <string_view>

namespace SparkleTools
{
	inline constexpr std::string_view kShowcaseName = "Showcase";

	std::filesystem::path ShowcaseDirectory(const std::filesystem::path& layoutRoot);
	std::filesystem::path ShowcaseCookedDirectory(const std::filesystem::path& productRoot);
	void InitializeShowcasePaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot = {});

	struct ToolOutputPaths final
	{
		std::filesystem::path BuildRoot;
		std::filesystem::path ArtifactRoot;
		std::filesystem::path ProductRoot;

		std::filesystem::path ToolBinaryDirectory(std::string_view toolName, std::string_view profileName) const;
		std::filesystem::path ToolScratchDirectory(std::string_view toolName, std::string_view profileName) const;
		std::filesystem::path ShowcaseBinaryDirectory(std::string_view profileName) const;
	};

	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot);
	ToolOutputPaths ResolveToolOutputPaths(const std::filesystem::path& workspaceRoot, std::string_view variant);
	std::filesystem::path ShaderDependencyManifestPath(const std::filesystem::path& cookedShaderRoot);
}
