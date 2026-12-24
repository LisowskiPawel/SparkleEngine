#pragma once

#include <span>

struct ShaderCompileResult;
struct ShaderCookPlan;
struct ShaderCookSettings;

// Replaces the accepted map, library and dependency records together. Results follow the plan's jobs.
void PublishShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const ShaderCookSettings& settings);
