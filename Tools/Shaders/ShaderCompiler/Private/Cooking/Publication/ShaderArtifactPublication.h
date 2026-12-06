#pragma once

#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "Cooking/ShaderCookResult.h"

#include <filesystem>
#include <span>

struct ShaderCookSettings;

ShaderCookResult PublishShaderArtifacts(
    const ShaderCookPipelinePlan& plan,
    std::span<const ShaderCompileResult> compileResults,
    const ShaderCookSettings& settings,
    const std::filesystem::path& outputDirectory);
