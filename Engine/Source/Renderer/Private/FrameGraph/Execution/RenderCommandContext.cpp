#include "FrameGraph/Execution/RenderCommandContext.h"

#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"

#include <format>

RenderCommandContext::RenderCommandContext(RhiCommandList& commandList) noexcept :
	m_commandList(commandList),
	m_bDetailedMarkers(PassExecutionDiagnostics::EmitsDetailedMarkers(commandList))
{
}

void RenderCommandContext::MarkDispatch(std::string_view name, std::uint32_t width, std::uint32_t height, std::uint32_t depth)
{
	if (m_bDetailedMarkers)
	{
		m_commandList.InsertDiagnosticMarker(std::format("{}.{}.{}x{}x{}", name, m_dispatchCount++, width, height, depth), {});
	}
}

void RenderCommandContext::DrawIndexedInstanced(std::uint32_t indexCount, std::uint32_t instanceCount)
{
	if (m_bDetailedMarkers)
	{
		m_commandList.InsertDiagnosticMarker(std::format("Draw.{}", m_drawCount++), {});
	}
	m_commandList.DrawIndexedInstanced(indexCount, instanceCount, 0, 0, 0);
}

void RenderCommandContext::Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ)
{
	MarkDispatch("Dispatch", groupCountX, groupCountY, groupCountZ);
	m_commandList.Dispatch(groupCountX, groupCountY, groupCountZ);
}

void RenderCommandContext::TraceRays(const RhiTraceRaysDesc& desc)
{
	MarkDispatch("TraceRays", desc.Width, desc.Height, desc.Depth);
	m_commandList.TraceRays(desc);
}
