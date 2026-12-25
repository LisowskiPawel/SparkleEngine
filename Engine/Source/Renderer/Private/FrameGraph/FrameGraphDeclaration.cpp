#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cassert>
#include <format>

void FrameGraph::AddPass(
	std::string_view name,
	FrameGraphPassKind kind,
	SetupCallback setup,
	ExecuteCallback execute,
	RhiQueueType queue,
	FrameGraphPassExecutionModel executionModel,
	std::function<void()> prepare)
{
	assert(queue != RhiQueueType::Compute || kind == FrameGraphPassKind::Compute);
	assert(queue != RhiQueueType::Copy || kind == FrameGraphPassKind::Transfer);

	std::vector<PassResourceDeclaration> declarations;
	PassResourceBuilder builder(declarations);
	setup(builder);

	const auto passIndex = static_cast<FrameGraphPassIndex>(m_compiledPlan.passes.size());
	m_compiledPlan.passes.push_back(
		FrameGraphPassNode{
			.index = passIndex,
			.passName = std::string(name),
			.kind = kind,
			.queue = queue,
			.eventScopeLabel = std::format("FrameGraph/{}/{}/{}", FrameGraphPassKindToString(kind), passIndex, name),
			.declarations = std::move(declarations),
			.executionModel = executionModel,
			.execute = std::move(execute),
			.prepare = std::move(prepare)
		});
}

void FrameGraph::ClearColorAttachments(std::string_view name, RenderViewportExtent extent, std::span<const FrameGraphTextureHandle> targets)
{
	FrameGraphRenderTargetBindings pass;
	if (targets.empty() || targets.size() > pass.Colors.size())
	{
		throw Diagnostics::Error("Raster clear requires a supported number of color attachments.");
	}
	pass.ColorCount = static_cast<std::uint32_t>(targets.size());
	for (std::size_t index = 0; index < targets.size(); ++index)
	{
		pass.Colors[index] = {.Handle = targets[index], .Load = FrameGraphAttachmentLoadAction::Clear, .Label = "ColorAttachment"};
	}

	AddPass(
		name,
		FrameGraphPassKind::Raster,
		[&pass](PassResourceBuilder& resources) { resources.DeclareRasterAttachments(pass); },
		[pass, extent](PassCommandContext& context)
		{
			RhiCommandList& commandList = context.Commands.GetRhiCommandList();
			commandList.SetScissorRect(RhiRect{.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(extent.Width), .Bottom = static_cast<std::int32_t>(extent.Height)});
			context.Resources.BeginRasterPass(commandList, pass);
			commandList.EndRasterPass();
		});
}

void FrameGraph::AddComputePass(const ShaderRegistrationDesc& shader, const PassParameterSet& bindings, const ComputeDispatchDesc& groupCount, RhiQueueType queue)
{
	AddPass(
		shader.ShaderName,
		FrameGraphPassKind::Compute,
		[&bindings](PassResourceBuilder& builder) { builder.DeclareParameterUsages(bindings); },
		[runtime = m_pipelineStateCache.GetOrCreateComputePipeline(shader), groupCount, &bindings](PassCommandContext& context)
		{
			RhiCommandList& commandList = context.Commands.GetRhiCommandList();
			context.Resources.BindGlobalDescriptorState(commandList);
			commandList.SetPipeline(runtime.Pipeline);
			BindPassParameters(commandList, context.Resources, runtime.BindingLayout, bindings, RhiBindPoint::Compute);
			context.Commands.Dispatch(groupCount.GroupCountX, groupCount.GroupCountY, groupCount.GroupCountZ);
		},
		queue,
		FrameGraphPassExecutionModel::TypedShader);
}

void FrameGraph::AddRayTracingPass(
	const ShaderRegistrationDesc& rayGeneration,
	const RayTracingPipelineInitializer& composition,
	const PassParameterSet& bindings,
	const RayTracingDispatchDimensions& dimensions)
{
	const auto& runtime = m_pipelineStateCache.GetOrCreateRayTracingPipeline(composition);
	const auto& shaderTable = runtime.GetShaderTable();
	const FrameGraphBufferDesc tableDesc = FrameGraphBufferDesc::Create(std::format("{}.ShaderTable", rayGeneration.ShaderName), shaderTable.GetSizeInBytes());
	const FrameGraphBufferHandle tableBuffer = ImportBuffer(tableDesc, shaderTable.GetResource(), RhiResourceState::RhiRayTracingShaderTable);

	AddPass(
		rayGeneration.ShaderName,
		FrameGraphPassKind::RayTracing,
		[&bindings, tableBuffer](PassResourceBuilder& builder)
		{
			builder.DeclareParameterUsages(bindings);
			builder.DeclareUsage(tableBuffer, ResourceUsage::RayTracingShaderTableRead, "ShaderTable");
		},
		[&runtime, dimensions, &bindings](PassCommandContext& context)
		{
			RhiCommandList& commandList = context.Commands.GetRhiCommandList();
			context.Resources.BindGlobalDescriptorState(commandList);
			commandList.SetRayTracingPipeline(runtime.GetPipeline());
			BindPassParameters(commandList, context.Resources, runtime.GetBindingLayout(), bindings, RhiBindPoint::RayTracing);
			context.Commands.TraceRays({.ShaderTable = &runtime.GetShaderTable(), .Width = dimensions.Width, .Height = dimensions.Height, .Depth = dimensions.Depth});
		},
		RhiQueueType::Graphics,
		FrameGraphPassExecutionModel::TypedShader);
}
