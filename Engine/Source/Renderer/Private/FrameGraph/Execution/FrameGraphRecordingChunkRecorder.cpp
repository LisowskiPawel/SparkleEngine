#include "FrameGraph/Execution/FrameGraphRecordingChunkRecorder.h"

#include "FrameGraph/Execution/RenderCommandContext.h"
#include "CVars/RendererCVars.h"
#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "Diagnostics/ScopedGpuScope.h"
#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <format>
#include <span>

FrameGraphRecordingChunkRecorder::FrameGraphRecordingChunkRecorder(const FrameGraph& frameGraph, const FrameGraphPlan& plan) noexcept :
	m_frameGraph(frameGraph),
	m_plan(plan)
{
}

void FrameGraphRecordingChunkRecorder::Record(const RecordingChunk& chunk, RhiCommandList& commandList) const
{
	std::string chunkLabel;
	if (CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off)
	{
		chunkLabel = std::format("GPU Frame/{}/Batch {}/RecordingChunk {}", RhiQueueTypeToString(chunk.Queue), chunk.SubmissionOrder.Batch, chunk.Index);
	}
	const ScopedGpuScope chunkScope(commandList, chunkLabel, {.Red = 180, .Green = 200, .Blue = 220, .Alpha = 255});

	RenderCommandContext commands(commandList);
	const auto& batch = m_plan.submissionBatches[chunk.SubmissionOrder.Batch];
	for (const FrameGraphPassIndex pass : std::span(batch.passes).subspan(chunk.SubmissionOrder.Position, chunk.PassCount))
	{
		RecordPass(m_plan.passes[pass], commandList, commands);
	}
}

void FrameGraphRecordingChunkRecorder::RecordPass(const FrameGraphPassNode& pass, RhiCommandList& commandList, RenderCommandContext& commands) const
{
	for (const PassResourceDeclaration& declaration : pass.declarations)
	{
		commandList.TrackResource(m_frameGraph.m_resourceRegistry.GetResource(declaration.handle).access.resource);
	}
	m_frameGraph.EmitTransientAliasingBarriers(commandList, pass.passName, pass.transientAliasingBarriers);
	m_frameGraph.EmitCompiledBarriers(commandList, pass.passName, pass.compiledBarriers);

	PassExecutionDiagnostics diagnostics(commandList, pass.eventScopeLabel, pass.kind);
	const bool bPassMarkers = CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off;
	const bool bPassScope = bPassMarkers || m_frameGraph.m_renderHardwareInterface.GetDiagnostics().RequiresBaselineScopes();
	const ScopedGpuScope passScope = bPassScope ? diagnostics.BeginPassGpuScope() : ScopedGpuScope{};

	PassCommandContext passContext{commands, diagnostics, FrameGraphResourceCommands{m_frameGraph}};
	pass.execute(passContext);
	if (pass.kind == EFrameGraphPassKind::ExternalProvider)
	{
		commandList.ResetBoundState();
	}
	m_frameGraph.EmitCompiledBarriers(commandList, pass.passName, pass.compiledReleaseBarriers);
}
