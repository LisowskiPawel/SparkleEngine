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

FrameGraphTextureHandle FrameGraphBuilder::ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentTexture(desc, initialState);
}

FrameGraphTextureHandle FrameGraphBuilder::CreateTexture(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTexture(desc);
}

FrameGraphTextureHistory FrameGraphBuilder::CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTextureHistory(desc);
}

FrameGraphBufferHandle FrameGraphBuilder::ReservePersistentBuffer(const FrameGraphBufferDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentBuffer(desc, initialState);
}

FrameGraphBufferHandle FrameGraphBuilder::CreateBuffer(const FrameGraphBufferDesc& desc) noexcept
{
	return m_frameGraph.CreateBuffer(desc);
}

FrameGraphAccelerationStructureHandle FrameGraphBuilder::ReservePersistentAccelerationStructure(std::string_view name, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentAccelerationStructure(name, initialState);
}

void FrameGraphBuilder::ExportTexture(FrameGraphTextureHandle handle, std::string_view name) noexcept
{
	m_frameGraph.ExportTexture(handle, name);
}

std::string FrameGraphBuilder::BuildRayTracingShaderTableKey(std::string_view label, const RayTracingPassPipelineRuntime& runtime, std::uint64_t recordLayoutGeneration)
{
	const std::string pipelineIdentity = std::to_string(reinterpret_cast<std::uintptr_t>(&runtime.Pipeline));
	const std::string shaderGeneration = std::to_string(runtime.Generation);
	const std::string layoutGeneration = std::to_string(recordLayoutGeneration);
	return std::string(label) + "." + pipelineIdentity + "." + shaderGeneration + "." + layoutGeneration;
}
