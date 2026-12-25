#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <span>

struct ShaderRegistrationDesc;

SPARKLE_RHI_API ShaderStageVisibility GetDefaultShaderVisibility(ShaderStage stage) noexcept;

SPARKLE_RHI_API ShaderParameterLayout BuildShaderParameterLayout(const ShaderRegistrationDesc& shader);
SPARKLE_RHI_API ShaderParameterLayout BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders);
