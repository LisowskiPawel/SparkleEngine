#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <filesystem>
#include <memory>
#include <wrl/client.h>

struct IDxcUtils;

struct ShaderMakeProducer;

ShaderCompileResult ReadShaderMakeOutput(
    const std::filesystem::path& root,
    const ShaderMakeProducer& producer,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing,
    Microsoft::WRL::ComPtr<IDxcUtils>& dxilReader);
