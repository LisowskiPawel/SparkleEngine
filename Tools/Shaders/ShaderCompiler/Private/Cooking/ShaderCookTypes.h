#pragma once

#include "Compiler/ShaderCompileRequest.h"
#include "RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "RHI/Public/Shaders/ShaderMap.h"

#include <string>
#include <optional>

struct ShaderCookDesc final
{
	ShaderTypeId shaderTypeId = 0;
	std::string shaderTypeName;
	ShaderStage stage = ShaderStage::Count;
	std::string sourcePath;
	std::string entryPoint;
	ShaderFeatureFlags features = ShaderFeatureFlags::None;
	RayTracingShaderMetadata rayTracing;
	PassParameterLayout parameterLayout;
	std::optional<ShaderParameterStructDescriptor> parameterStruct;
};
