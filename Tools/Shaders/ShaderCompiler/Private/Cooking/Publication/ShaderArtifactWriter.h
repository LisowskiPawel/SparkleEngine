#pragma once

#include <filesystem>
#include <span>

struct ShaderCookPipelinePlan;
struct ShaderCompileResult;

namespace ShaderArtifactWriter
{
	void Write(
	    const ShaderCookPipelinePlan& plan,
	    std::span<const ShaderCompileResult> compileResults,
	    bool bReplaceCompleteCatalog,
	    const std::filesystem::path& mapPath,
	    const std::filesystem::path& libraryPath,
	    const std::filesystem::path& stagedMapPath,
	    const std::filesystem::path& stagedLibraryPath);
}
