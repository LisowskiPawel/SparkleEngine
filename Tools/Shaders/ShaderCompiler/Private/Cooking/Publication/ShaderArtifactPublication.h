#pragma once

#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "Cooking/ShaderCookResult.h"

#include <filesystem>

struct ShaderCookSettings;
class ShaderCompileBatch;

ShaderCookResult PublishShaderArtifacts(
    const ShaderCookPipelinePlan& plan,
    const ShaderCompileBatch& compileResults,
    const ShaderCookSettings& settings,
    const std::filesystem::path& outputDirectory);
