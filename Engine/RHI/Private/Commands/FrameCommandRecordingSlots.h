#pragma once

#include "Commands/RhiQueue.h"

class RenderCommandList;

inline constexpr std::uint32_t CommandSlotsPerFrameQueue = 8;
inline constexpr std::size_t CommandSlotsPerFrame = CommandSlotsPerFrameQueue * RhiQueueTypeCount;
inline constexpr std::uint64_t CommandRecordingUploadPageBytes = 256 * 1024;

std::size_t CommandSlotQueueOffset(std::size_t frameSlot, ERhiQueueType queue) noexcept;

struct CommandRecordingSlot
{
	enum class Status : std::uint8_t
	{
		Available,
		Recording,
		Closed,
		Submitted,
		Discarded,
	};

	std::uint32_t FrameSlot = 0;
	std::uint32_t ContextIndex = 0;
	ERhiQueueType QueueType = ERhiQueueType::Graphics;
	Status State = Status::Available;

	void AssignIdentity(std::size_t ordinal) noexcept;
	void CompleteSubmission(RenderCommandList& commandList, RhiSubmissionToken token, RhiSubmissionState& retirement) noexcept;
};
