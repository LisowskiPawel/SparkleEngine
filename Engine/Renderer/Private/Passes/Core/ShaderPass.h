#pragma once

#include "ShaderParameters/PassParameterSet.h"

#include <cstdint>

class RenderCommandContext;
class RenderCommandList;
class FrameGraphResourceCommands;
class RenderBindingLayout;
class RenderPipeline;
class RayTracingPipeline;
struct RenderViewportExtent;

struct ComputeDispatchDesc
{
	std::uint32_t GroupCountX = 1;
	std::uint32_t GroupCountY = 1;
	std::uint32_t GroupCountZ = 1;

	static ComputeDispatchDesc Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept;
};

struct RayTracingDispatchDimensions final
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint32_t Depth = 1;
};

void DispatchComputeShaderPass(RenderCommandContext& commandContext, const ComputeDispatchDesc& dispatch) noexcept;
void BindComputeShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RenderPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept;

void BindRasterShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RenderPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept;
void BindRayTracingShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RayTracingPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept;
