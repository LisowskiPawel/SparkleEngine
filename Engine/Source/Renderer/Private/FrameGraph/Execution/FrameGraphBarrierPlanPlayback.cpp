#include "PCH.h"
#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Diagnostics/PassExecutionDiagnostics.h"
#include "RHI/Public/Commands/RenderCommandList.h"

#include <format>

static void InsertBarrierMarker(RenderCommandList& commandList, std::string_view passName, std::string_view barrierKind)
{
	if (PassExecutionDiagnostics::EmitsDetailedMarkers(commandList))
	{
		constexpr RhiDiagnosticLabelColor markerColor{.Red = 120, .Green = 160, .Blue = 220, .Alpha = 255};
		commandList.InsertDiagnosticMarker(std::format("Renderer.FrameGraph.{}.{}", passName, barrierKind), markerColor);
	}
}

RhiResourceHandle FrameGraph::RequireBarrierResource(std::string_view passName, FrameGraphResourceHandle handle) const noexcept
{
	const RhiResourceHandle resource = ResolveResource(handle);
	if (!resource)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.FrameGraph");
		const auto message = std::format("Frame graph barrier in pass '{}' has no native resource for '{}' (handle {}).", passName, m_resourceRegistry.GetMetadata(handle).debugName, handle.index);
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}
	return resource;
}

void FrameGraph::EmitTransientAliasingBarriers(RenderCommandList& commandList, std::string_view passName, const std::vector<FrameGraphAliasingBarrier>& barriers) const
{
	if (!barriers.empty())
	{
		InsertBarrierMarker(commandList, passName, "AliasingBarriers");
	}
	for (const FrameGraphAliasingBarrier& barrier : barriers)
	{
		commandList.AliasResource(RequireBarrierResource(passName, barrier.beforeHandle), RequireBarrierResource(passName, barrier.afterHandle));
	}
}

void FrameGraph::EmitCompiledBarriers(RenderCommandList& commandList, std::string_view passName, const std::vector<FrameGraphBarrier>& barriers) const
{
	if (!barriers.empty())
	{
		InsertBarrierMarker(commandList, passName, "ResourceBarriers");
	}
	for (const FrameGraphBarrier& barrier : barriers)
	{
		const RhiResourceHandle resource = RequireBarrierResource(passName, barrier.handle);
		if (barrier.type == FrameGraphBarrier::Type::Transition)
		{
			commandList.TransitionResource(resource, barrier.before, barrier.after);
		}
		else
		{
			commandList.UnorderedAccessBarrier(resource);
		}
	}
}
