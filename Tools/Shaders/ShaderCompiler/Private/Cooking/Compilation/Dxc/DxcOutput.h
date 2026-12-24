#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <filesystem>

struct DxcProducer;

ShaderCompileResult ReadDxcOutput(const std::filesystem::path& root, const DxcProducer& producer, ShaderCompileInvocation invocation);
