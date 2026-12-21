#pragma once

#include "Bindings/RenderBindingLayout.h"

#include <optional>
#include <span>
#include <string_view>
#include <vector>

class PassParameterLayout;

struct RhiReflectedBindingLocation final
{
	RhiBindingPoint BindingPoint = {};
	ShaderStageMask VisibilityMask = ShaderStageMask::None;
};

std::optional<CompiledBindingType> ResolveCompiledBindingType(ShaderParameterSemanticKind kind, bool bInlineUniformData) noexcept;

std::vector<RhiReflectedBindingLocation> ResolveShaderBindingLocations(
    std::span<const ResolvedShader> shaders,
    const PassParameterLayout& parameterLayout,
    std::string_view bindingName,
    ShaderParameterSemanticKind semanticKind);
