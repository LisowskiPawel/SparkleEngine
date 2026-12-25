#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"

class FrameGraph;
class RenderCommandContext;
class RhiCommandList;

class FrameGraphRecordingChunkRecorder final
{
public:
	FrameGraphRecordingChunkRecorder(const FrameGraph& frameGraph, const FrameGraphPlan& plan) noexcept;

	void Record(const RecordingChunk& chunk, RhiCommandList& commandList) const;

private:
	void RecordPass(const FrameGraphPassNode& pass, RhiCommandList& commandList, RenderCommandContext& commands) const;

	const FrameGraph& m_frameGraph;
	const FrameGraphPlan& m_plan;
};
