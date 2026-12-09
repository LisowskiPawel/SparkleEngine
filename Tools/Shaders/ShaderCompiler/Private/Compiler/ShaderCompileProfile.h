#pragma once

#include "Compiler/ShaderCompileRequest.h"

#include <string>

// Fixed SPIR-V ABI shared by compile identity and DXC's native option mapping.
inline constexpr bool bSpirVUseDirectXBufferLayout = true;
inline constexpr bool bSpirVUseUnknownStorageImageFormat = true;

const char* GetShaderModelProfileName(ShaderTarget target);
std::string BuildShaderTargetProfile(const ShaderCompileRequest& request);
