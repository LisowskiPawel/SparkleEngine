#pragma once

namespace Files
{
	struct FilePublication;
}

struct ShaderCookPipelinePlan;
class ShaderCompileBatch;

namespace ShaderArtifactWriter
{
	void Write(
	    const ShaderCookPipelinePlan& plan,
	    const ShaderCompileBatch& compileResults,
	    bool bReplaceCompleteCatalog,
	    const Files::FilePublication& map,
	    const Files::FilePublication& library);
}
