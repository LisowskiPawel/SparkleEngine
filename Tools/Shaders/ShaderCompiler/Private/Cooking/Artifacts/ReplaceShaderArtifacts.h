// Replaces the accepted cooked shader set as a whole, so readers never observe a half-written cook.

#pragma once

#include <span>

struct ShaderCompileResult;
struct ShaderCookPlan;
struct ShaderCookSettings;
class ShaderSourceSnapshot;

// Results follow the plan's jobs.
void ReplaceShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const ShaderSourceSnapshot& sources, const ShaderCookSettings& settings);
