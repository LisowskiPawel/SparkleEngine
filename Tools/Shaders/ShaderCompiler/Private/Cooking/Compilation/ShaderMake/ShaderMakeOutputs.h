#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <filesystem>
#include <memory>

struct ShaderMakeProducer;

ShaderCompileResult ReadShaderMakeOutput(
    const std::filesystem::path& root,
    const ShaderMakeProducer& producer,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing);
