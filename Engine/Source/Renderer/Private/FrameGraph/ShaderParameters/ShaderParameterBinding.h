// Reads a pass's shader parameters through their reflection: what they use of the graph, and how they bind to a pipeline.

#pragma once

#include "FrameGraph/PassResourceDeclaration.h"

#include <cstdint>
#include <span>
#include <vector>

class FrameGraphPassResources;
class RhiBindingLayout;
class RhiCommandList;
enum class RhiBindPoint : std::uint8_t;
struct ShaderParameterStructDesc;

// One shader's parameter struct and the reflection that describes it.
struct ShaderParameterView final
{
	const ShaderParameterStructDesc& Desc;
	const void* Parameters;
};

// A pass uses every graph resource in its shader parameters the way the parameter's kind says. Each must be set by now.
void AppendParameterUsages(std::vector<PassResourceDeclaration>& declarations, const ShaderParameterView& view);

// A parameter that several views declare is taken from the first.
void BindShaderParameters(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayout& layout, std::span<const ShaderParameterView> views, RhiBindPoint bindPoint);
