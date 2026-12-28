// Replaces the accepted cooked shader set as a whole, so readers never observe a half-written cook.

#pragma once

#include "CookExecution/Public/StagedFileSet.h"

#include <span>

struct ShaderCompileResult;
struct ShaderCookPlan;
struct ShaderCookSettings;
class ShaderSourceSnapshot;

// Results follow the plan's jobs.
void ReplaceShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const ShaderSourceSnapshot& sources, const ShaderCookSettings& settings);

// Encodes the runtime shader map and code library, merging new compiles with entries kept from the accepted set.
void WriteShaderArtifacts(
	const ShaderCookPlan& plan,
	std::span<const ShaderCompileResult> results,
	bool bRetainAcceptedEntries,
	const SparkleTools::StagedFile& map,
	const SparkleTools::StagedFile& library);
