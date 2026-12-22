#include "Commands/FrameCommandRecordingSlots.h"
#include "Commands/RenderCommandList.h"

#include <cassert>

std::size_t CommandSlotQueueOffset(std::size_t frameSlot, ERhiQueueType queue) noexcept
{
	return frameSlot * CommandSlotsPerFrame + RhiQueueTypeToIndex(queue) * CommandSlotsPerFrameQueue;
}

void CommandRecordingSlot::AssignIdentity(std::size_t ordinal) noexcept
{
	FrameSlot = static_cast<std::uint32_t>(ordinal / CommandSlotsPerFrame);
	const auto frameOffset = ordinal % CommandSlotsPerFrame;
	QueueType = static_cast<ERhiQueueType>(frameOffset / CommandSlotsPerFrameQueue);
	ContextIndex = static_cast<std::uint32_t>(frameOffset % CommandSlotsPerFrameQueue);
}

void CommandRecordingSlot::CompleteSubmission(RenderCommandList& commandList, RhiSubmissionToken token, RhiSubmissionState& retirement) noexcept
{
	commandList.ResolveTrackedResources(token);
	State = Status::Submitted;
	assert(!token.IsValid() || token.Queue == QueueType);
	retirement.MarkUsed(token);
}
