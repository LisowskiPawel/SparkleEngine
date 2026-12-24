#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <span>

struct ShaderRegistrationDesc;

SPARKLE_RHI_API ShaderStageVisibility GetDefaultShaderVisibility(ShaderStage stage) noexcept;

SPARKLE_RHI_API PassParameterLayout BuildShaderParameterLayout(const ShaderRegistrationDesc& shader);
SPARKLE_RHI_API PassParameterLayout BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders);
