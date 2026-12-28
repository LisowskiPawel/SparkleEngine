// Builds the parameter layout that the registered shaders of a pipeline share.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"

#include <span>
#include <vector>

struct ShaderRegistrationDesc;

SPARKLE_RHI_API std::vector<ShaderParameterDesc> BuildShaderParameterLayout(const ShaderRegistrationDesc& shader);
SPARKLE_RHI_API std::vector<ShaderParameterDesc> BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders);
