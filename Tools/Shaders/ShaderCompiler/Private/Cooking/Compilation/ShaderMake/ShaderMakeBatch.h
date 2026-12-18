#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <cstddef>
#include <span>
#include <vector>

struct ShaderCookSettings;
class ShaderSourceSnapshot;

std::vector<ShaderCompileResult> CompileShaderMakeProducers(
    const ShaderCookSettings& settings,
    std::span<const ShaderCompileJob> jobs,
    std::span<const std::size_t> producerIndices,
    const ShaderSourceSnapshot& sources);
