#include "PCH.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

FrameGraphBuilder::FrameGraphBuilder(FrameGraph& frameGraph, const RenderPassRuntimeCache& renderPassRuntimeCache) noexcept :
	m_frameGraph(frameGraph),
	m_renderPassRuntimeCache(renderPassRuntimeCache)
{
}

void FrameGraphBuilder::AddPass(std::string_view name, EFrameGraphPassKind kind, FrameGraph::SetupCallback setup, FrameGraph::ExecuteCallback execute, EFrameGraphQueuePreference queuePreference)
{
	m_frameGraph.AddPass(name, kind, queuePreference, std::move(setup), std::move(execute));
}

void FrameGraphBuilder::ClearColorAttachments(std::string_view name, RenderViewportExtent extent, std::span<const FrameGraphTextureHandle> targets)
{
	FrameGraphRasterPass pass;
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
		EFrameGraphPassKind::Raster,
		[pass](PassResourceBuilder& resources) { resources.DeclareRasterAttachments(pass); },
		[pass, extent](PassCommandContext& context)
		{
			RenderCommandList& commandList = context.Commands.GetRenderCommandList();
			const RhiRect scissorRect{.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(extent.Width), .Bottom = static_cast<std::int32_t>(extent.Height)};
			commandList.SetScissorRect(scissorRect);
			context.Resources.BeginRasterPass(commandList, pass);
			commandList.EndRasterPass();
		});
}

FrameGraphTextureHandle FrameGraphBuilder::ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ImportBackBuffer(desc, initialState);
}

FrameGraphTextureHandle FrameGraphBuilder::ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle view, ResourceState state) noexcept
{
	return m_frameGraph.ImportTexture(desc, resource, view, state);
}

FrameGraphTextureHandle FrameGraphBuilder::CreateTexture(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTexture(desc);
}

FrameGraphTextureHistory FrameGraphBuilder::CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTextureHistory(desc);
}

FrameGraphBufferHandle FrameGraphBuilder::ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, ResourceState state) noexcept
{
	return m_frameGraph.ImportBuffer(desc, resource, state);
}

FrameGraphBufferHandle FrameGraphBuilder::CreateBuffer(const FrameGraphBufferDesc& desc) noexcept
{
	return m_frameGraph.CreateBuffer(desc);
}

FrameGraphAccelerationStructureHandle FrameGraphBuilder::ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource) noexcept
{
	return m_frameGraph.ImportAccelerationStructure(name, resource);
}

void FrameGraphBuilder::ExportTexture(FrameGraphTextureHandle handle) noexcept
{
	m_frameGraph.ExportTexture(handle);
}

void FrameGraphBuilder::AddComputePass(
    std::string_view label,
    const ShaderRegistrationDesc& shader,
    const PassParameterSet& bindings,
    const ComputeDispatchDesc& groupCount,
    EFrameGraphQueuePreference queuePreference)
{
	const auto runtime = m_renderPassRuntimeCache.MaterializeComputeShaderRuntime(shader);
	const std::string diagnosticLabel(label);
	const bool bBindingsValid = bindings.HasAllRequiredBindings();
	m_frameGraph.AddPass(
	    label,
	    EFrameGraphPassKind::Compute,
	    queuePreference,
	    [&bindings](PassResourceBuilder& builder) { builder.DeclareParameterUsages(bindings); },
	    [runtime, groupCount, diagnosticLabel, bBindingsValid, &bindings](PassCommandContext& context)
	    {
		    if (!bBindingsValid)
		    {
			    bindings.ReportInvalidBindings(diagnosticLabel.c_str());
		    }
		    BindComputeShaderPass(context.Commands.GetRenderCommandList(), context.Resources, runtime.BindingLayout, runtime.Pipeline, bindings);
		    DispatchComputeShaderPass(context.Commands, groupCount);
	    },
	    FrameGraphPassExecutionModel::TypedShader);
}

void FrameGraphBuilder::AddRayTracingPass(std::string_view label, const RayTracingPipelineRuntime& runtime, const PassParameterSet& bindings, const RayTracingDispatchDimensions& dimensions)
{
	const auto& shaderTable = runtime.GetShaderTable();
	const std::string bufferName = std::string(label) + ".ShaderTable";
	const FrameGraphBufferDesc bufferDesc = FrameGraphBufferDesc::Create(bufferName, shaderTable.GetSizeInBytes());
	const FrameGraphBufferHandle buffer = m_frameGraph.ImportBuffer(bufferDesc, shaderTable.GetResource(), ResourceState::RayTracingShaderTable);

	const std::string diagnosticLabel(label);
	const bool bBindingsValid = bindings.HasAllRequiredBindings();
	m_frameGraph.AddPass(
	    label,
	    EFrameGraphPassKind::RayTracing,
	    EFrameGraphQueuePreference::Graphics,
	    [&bindings, buffer](PassResourceBuilder& builder)
	    {
		    builder.DeclareParameterUsages(bindings);
		    builder.DeclareUsage(buffer.GetResourceHandle(), ResourceUsage::RayTracingShaderTableRead, "ShaderTable");
	    },
	    [&runtime, dimensions, diagnosticLabel, bBindingsValid, &bindings](PassCommandContext& context)
	    {
		    if (!bBindingsValid)
		    {
			    bindings.ReportInvalidBindings(diagnosticLabel.c_str());
		    }
		    BindRayTracingShaderPass(context.Commands.GetRenderCommandList(), context.Resources, runtime.GetBindingLayout(), runtime.GetPipeline(), bindings);
		    context.Commands.TraceRays({.ShaderTable = &runtime.GetShaderTable(), .Width = dimensions.Width, .Height = dimensions.Height, .Depth = dimensions.Depth});
	    },
	    FrameGraphPassExecutionModel::TypedShader);
}
