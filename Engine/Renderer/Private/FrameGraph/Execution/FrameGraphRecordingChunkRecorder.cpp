#include "FrameGraph/Execution/FrameGraphRecordingChunkRecorder.h"

#include "Commands/RenderCommandContext.h"
#include "Diagnostics/ScopedGpuScope.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Diagnostics/PassExecutionDiagnostics.h"
#include "FrameGraph/Diagnostics/FrameGraphExecutionDiagnostics.h"
#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "FrameGraph/FrameGraph.h"
#include "Debug/RendererCVars.h"

#include <format>
#include <span>

FrameGraphRecordingChunkRecorder::FrameGraphRecordingChunkRecorder(const FrameGraph& frameGraph, const FrameGraphPlan& plan) noexcept :
	m_frameGraph(frameGraph),
	m_plan(plan)
{
}

void FrameGraphRecordingChunkRecorder::Record(const RecordingChunk& chunk, RenderCommandList& commandList) const
{
	RenderCommandContext commands(commandList);
	FrameGraphExecutionDiagnostics graphDiagnostics(m_frameGraph.m_renderHardwareInterface.GetDiagnostics(), commandList);
	if (graphDiagnostics.ShouldEmitDetailedMarkers())
	{
		commands.EnableDrawDispatchDiagnostics();
	}

	auto chunkScope = BeginChunkScope(chunk, commandList);
	const auto& batch = m_plan.submissionBatches[chunk.SubmissionOrder.Batch];
	const auto passes = std::span(batch.passes).subspan(chunk.SubmissionOrder.Position, chunk.PassCount);
	for (const FrameGraphPassIndex pass : passes)
	{
		RecordPass(pass, commandList, commands, graphDiagnostics);
	}
}

ScopedGpuScope FrameGraphRecordingChunkRecorder::BeginChunkScope(const RecordingChunk& chunk, RenderCommandList& commands) const
{
	const bool bMarkersEnabled = CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off;
	if (!bMarkersEnabled || !commands.SupportsDiagnosticScopes())
	{
		return {};
	}

	const std::string chunkLabel = std::format("GPU Frame/{}/Batch {}/RecordingChunk {}", RhiQueueTypeToString(chunk.Queue), chunk.SubmissionOrder.Batch, chunk.Index);
	const RhiDiagnosticLabelColor color{.Red = 180, .Green = 200, .Blue = 220, .Alpha = 255};
	return ScopedGpuScope(commands, chunkLabel, color);
}

void FrameGraphRecordingChunkRecorder::RecordPass(FrameGraphPassIndex passIndex, RenderCommandList& commandList, RenderCommandContext& commands, FrameGraphExecutionDiagnostics& graphDiagnostics) const
{
	const FrameGraphPassNode& passRecord = m_plan.passes[passIndex];
	PreparePassResources(passRecord, commandList, graphDiagnostics);

	PassExecutionDiagnostics passDiagnostics(commandList, passRecord.eventScopeLabel, passRecord.kind);
	auto passScope = graphDiagnostics.BeginPassScope(passDiagnostics);
	ExecutePass(passIndex, commandList, commands, passDiagnostics);
	m_frameGraph.EmitCompiledBarriers(commandList, passRecord.passName, passRecord.compiledReleaseBarriers);
}

void FrameGraphRecordingChunkRecorder::PreparePassResources(const FrameGraphPassNode& pass, RenderCommandList& commandList, FrameGraphExecutionDiagnostics& diagnostics) const
{
	TrackPassResources(pass, commandList);
	diagnostics.InsertPassAliasingBarrierMarker(pass);
	m_frameGraph.EmitTransientAliasingBarriers(commandList, pass.passName, pass.transientAliasingBarriers);
	diagnostics.InsertPassResourceBarrierMarker(pass);
	m_frameGraph.EmitCompiledBarriers(commandList, pass.passName, pass.compiledBarriers);
}

void FrameGraphRecordingChunkRecorder::ExecutePass(FrameGraphPassIndex passIndex, RenderCommandList& commandList, RenderCommandContext& commands, PassExecutionDiagnostics& diagnostics) const
{
	PassCommandContext passContext{commands, diagnostics, FrameGraphResourceCommands{m_frameGraph}};
	const FrameGraphPassNode& pass = m_plan.passes[passIndex];
	pass.execute(passContext);
	if (pass.kind == EFrameGraphPassKind::ExternalProvider)
	{
		commandList.ResetBoundState();
	}
}

void FrameGraphRecordingChunkRecorder::TrackPassResources(const FrameGraphPassNode& pass, RenderCommandList& commandList) const
{
	for (const PassResourceDeclaration& declaration : pass.declarations)
	{
		if (declaration.handle.IsValid())
		{
			commandList.TrackResource(m_frameGraph.m_resourceRegistry.GetResource(declaration.handle).access.resource);
		}
	}
}
