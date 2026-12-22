#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <filesystem>
#include <optional>

struct DxcProducer;

ShaderCompileResult ReadDxcOutput(const std::filesystem::path& root, const DxcProducer& producer, ShaderCompileInvocation invocation, std::optional<ShaderCompileInvocation> preprocessing);
