#pragma once

#include "Compiler/ShaderCompileRequest.h"

#include <string>

// Fixed SPIR-V ABI shared by compile identity and DXC's native option mapping.
inline constexpr bool bSpirVUseDirectXBufferLayout = true;
inline constexpr bool bSpirVUseUnknownStorageImageFormat = true;

struct ShaderNativeTarget final
{
	const char* ShaderModel;
	const char* VulkanEnvironment;
	std::uint32_t ModuleVersion;
};

const ShaderNativeTarget& GetShaderNativeTarget(ShaderTarget target) noexcept;
const char* GetShaderCompileStagePrefix(ShaderStage stage) noexcept;
std::string BuildShaderTargetProfile(const ShaderCompileRequest& request);
