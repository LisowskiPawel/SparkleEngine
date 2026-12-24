#pragma once

#include <span>

namespace Files
{
	struct FilePublication;
}

struct ShaderCompileResult;
struct ShaderCookPlan;

namespace ShaderArtifactWriter
{
	void Write(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, bool bRetainAcceptedEntries, const Files::FilePublication& map, const Files::FilePublication& library);
}
