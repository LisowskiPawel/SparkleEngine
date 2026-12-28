// The kinds of pass a frame can add: a callback, a clear, a raster pass, a compute dispatch and a ray dispatch.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "FrameGraph/Pipeline/RayTracingPipelineState.h"
#include "RHI/Public/Commands/RhiCommandList.h"

#include <algorithm>
#include <cassert>
#include <format>

void FrameGraph::AddPass(std::string_view name, FrameGraphPassKind kind, std::vector<PassResourceDeclaration> declarations, ExecuteCallback execute, RhiQueueType queue)
{
	assert(queue == RhiQueueType::Graphics || kind == FrameGraphPassKind::Compute);
	assert(
		std::ranges::all_of(
			declarations,
			[](const PassResourceDeclaration& declaration)
			{
				const bool bHandleValid = declaration.Handle.IsValid();
				return bHandleValid;
			}));

	const auto passName = FrameGraphPassKindToString(kind);
	const auto passCount = m_plan.Passes.size();
	m_plan.Passes.push_back(
		{.Name = std::string(name),
			.Kind = kind,
			.Queue = queue,
			.EventScopeLabel = std::format("FrameGraph/{}/{}/{}", passName, passCount, name),
			.Declarations = std::move(declarations),
			.Execute = std::move(execute)});
}

static void AppendAttachmentUsages(std::vector<PassResourceDeclaration>& declarations, const FrameGraphRenderTargetBindings& attachments)
{
	for (const FrameGraphAttachmentBinding& color : std::span(attachments.Colors).first(attachments.ColorCount))
	{
		declarations.push_back({color.Handle, ResourceUsage::RenderTarget});
	}

	if (attachments.bHasDepthStencil)
	{
		declarations.push_back({attachments.DepthStencil.Handle, ResourceUsage::DepthWrite});
	}
}

void FrameGraph::ClearColorAttachments(std::string_view name, std::span<const FrameGraphTextureHandle> targets)
{
	FrameGraphRenderTargetBindings attachments;
	const bool bInvalidTargetCount = targets.empty() || targets.size() > attachments.Colors.size();
	if (bInvalidTargetCount)
	{
		throw Diagnostics::Error("Raster clear requires a supported number of color attachments.");
	}

	for (const FrameGraphTextureHandle target : targets)
	{
		attachments.Colors[attachments.ColorCount++] = {.Handle = target, .Load = FrameGraphAttachmentLoadAction::Clear};
	}

	const RenderViewportExtent extent = m_resources[targets.front().Index].TextureDesc.Extent;
	const RhiRect clearedRect{.Right = static_cast<std::int32_t>(extent.Width), .Bottom = static_cast<std::int32_t>(extent.Height)};
	AddRasterPass(
		name,
		attachments,
		{},
		[attachments, clearedRect](PassCommandContext& context)
		{
			context.CommandList.SetScissorRect(clearedRect);
			context.Resources.BeginRasterPass(context.CommandList, attachments);
			context.CommandList.EndRasterPass();
		});
}

void FrameGraph::AddRasterPass(std::string_view name, const FrameGraphRenderTargetBindings& attachments, std::span<const ShaderParameterView> parameters, ExecuteCallback execute)
{
	std::vector<PassResourceDeclaration> declarations;
	AppendAttachmentUsages(declarations, attachments);

	for (const ShaderParameterView& view : parameters)
	{
		AppendParameterUsages(declarations, view);
	}

	AddPass(name, FrameGraphPassKind::Raster, std::move(declarations), std::move(execute));
}

void FrameGraph::AddComputePass(const ShaderRegistrationDesc& shader, const void* parameters, const ComputeDispatchDesc& groupCount, RhiQueueType queue)
{
	const PipelineState pipeline = m_pipelineStateCache.GetOrCreateComputePipeline(shader);
	const ShaderParameterView view{shader.GetParameterStructDescriptor(), parameters};
	std::vector<PassResourceDeclaration> declarations;
	AppendParameterUsages(declarations, view);
	AddPass(
		shader.ShaderName,
		FrameGraphPassKind::Compute,
		std::move(declarations),
		[pipeline, view, groupCount](PassCommandContext& context)
		{
			context.Resources.BindGlobalDescriptorState(context.CommandList);
			context.CommandList.SetPipeline(pipeline.Pipeline);
			BindShaderParameters(context.CommandList, context.Resources, pipeline.BindingLayout, std::span(&view, 1), RhiBindPoint::Compute);
			context.CommandList.Dispatch(groupCount.GroupCountX, groupCount.GroupCountY, groupCount.GroupCountZ);
		},
		queue);
}

void FrameGraph::AddRayTracingPass(const ShaderRegistrationDesc& rayGeneration, const RayTracingPipelineInitializer& initializer, const void* parameters, RenderViewportExtent extent)
{
	const RayTracingPipelineState& pipeline = m_pipelineStateCache.GetOrCreateRayTracingPipeline(initializer);
	const RhiRayTracingShaderTable& shaderTable = pipeline.GetShaderTable();
	const FrameGraphBufferDesc tableDesc{.Name = std::format("{}.ShaderTable", rayGeneration.ShaderName), .SizeInBytes = shaderTable.GetSizeInBytes()};
	const auto& shaderTableResource = shaderTable.GetResource();
	const FrameGraphBufferHandle tableBuffer = RegisterExternalBuffer(tableDesc, shaderTableResource, RhiResourceState::RayTracingShaderTable);

	const ShaderParameterView view{rayGeneration.GetParameterStructDescriptor(), parameters};
	std::vector<PassResourceDeclaration> declarations{{tableBuffer, ResourceUsage::RayTracingShaderTableRead}};
	AppendParameterUsages(declarations, view);
	AddPass(
		rayGeneration.ShaderName,
		FrameGraphPassKind::RayTracing,
		std::move(declarations),
		[&pipeline, view, extent](PassCommandContext& context)
		{
			context.Resources.BindGlobalDescriptorState(context.CommandList);
			const auto& pipelineHandle = pipeline.GetPipeline();
			context.CommandList.SetRayTracingPipeline(pipelineHandle);

			const auto& bindingLayout = pipeline.GetBindingLayout();
			BindShaderParameters(context.CommandList, context.Resources, bindingLayout, std::span(&view, 1), RhiBindPoint::RayTracing);
			context.CommandList.TraceRays({.ShaderTable = &pipeline.GetShaderTable(), .Width = extent.Width, .Height = extent.Height, .Depth = 1});
		});
}
