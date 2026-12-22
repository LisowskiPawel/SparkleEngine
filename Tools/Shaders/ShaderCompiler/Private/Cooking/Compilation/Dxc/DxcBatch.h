#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <span>
#include <vector>

class ShaderSourceSnapshot;

std::vector<ShaderCompileResult> CompileDxcProducers(std::span<const ShaderCompileJob> jobs, std::span<const std::size_t> producerIndices, const ShaderSourceSnapshot& sources);
