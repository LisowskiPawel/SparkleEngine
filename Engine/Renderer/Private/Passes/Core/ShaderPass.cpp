#include "Passes/Core/ShaderPass.h"

#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "Commands/RenderCommandContext.h"
#include "Core/Public/Math/MathUtils.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "ShaderParameters/PassParameterSet.h"

#include <cassert>

ComputeDispatchDesc ComputeDispatchDesc::Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept
{
	const auto groupsX = MathUtils::DivideRoundUp(extent.Width, threadsX);
	const auto groupsY = MathUtils::DivideRoundUp(extent.Height, threadsY);
	return {groupsX, groupsY, 1u};
}

void DispatchComputeShaderPass(RenderCommandContext& commandContext, const ComputeDispatchDesc& dispatch) noexcept
{
	assert(dispatch.GroupCountX > 0);
	assert(dispatch.GroupCountY > 0);
	assert(dispatch.GroupCountZ > 0);
	commandContext.Dispatch(dispatch.GroupCountX, dispatch.GroupCountY, dispatch.GroupCountZ);
}

void BindComputeShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RenderPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept
{
	resources.BindGlobalDescriptorState(commandList);

	commandList.SetPipeline(pipeline);

	BindPassParameters(commandList, resources, bindingLayout, parameterSet, ERhiBindPoint::Compute);
}

void BindRasterShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RenderPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept
{
	resources.BindGlobalDescriptorState(commandList);

	commandList.SetPipeline(pipeline);

	BindPassParameters(commandList, resources, bindingLayout, parameterSet, ERhiBindPoint::Graphics);
}

void BindRayTracingShaderPass(
	RenderCommandList& commandList,
	const FrameGraphResourceCommands& resources,
	const RenderBindingLayout& bindingLayout,
	const RayTracingPipeline& pipeline,
	const PassParameterSet& parameterSet) noexcept
{
	resources.BindGlobalDescriptorState(commandList);
	commandList.SetRayTracingPipeline(pipeline);
	BindPassParameters(commandList, resources, bindingLayout, parameterSet, ERhiBindPoint::RayTracing);
}
