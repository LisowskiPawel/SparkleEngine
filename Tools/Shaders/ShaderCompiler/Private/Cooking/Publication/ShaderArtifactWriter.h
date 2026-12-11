#pragma once

#include <filesystem>

struct ShaderCookPipelinePlan;
class ShaderCompileBatch;

namespace ShaderArtifactWriter
{
	void Write(
	    const ShaderCookPipelinePlan& plan,
	    const ShaderCompileBatch& compileResults,
	    bool bReplaceCompleteCatalog,
	    const std::filesystem::path& mapPath,
	    const std::filesystem::path& libraryPath,
	    const std::filesystem::path& stagedMapPath,
	    const std::filesystem::path& stagedLibraryPath);
}
