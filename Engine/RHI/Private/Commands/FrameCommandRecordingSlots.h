#pragma once

#include "Commands/RhiCommandRecordingLease.h"

#include <array>
#include <cassert>
#include <span>
#include <vector>

inline constexpr std::uint32_t CommandSlotsPerFrameQueue = 8;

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
};

template <typename Slot> class FrameCommandRecordingSlots final
{
public:
	static constexpr std::uint64_t UploadPageCapacityInBytes = 256 * 1024;

	struct Queue final
	{
		std::array<Slot, CommandSlotsPerFrameQueue> Slots;
		RhiSubmissionToken RetirementToken;
	};

	explicit FrameCommandRecordingSlots(std::uint32_t frameCount) : m_frames(frameCount) {}

	std::size_t FrameIndex(std::uint32_t index) const noexcept { return index % m_frames.size(); }
	auto& Frame(std::uint32_t index) noexcept { return m_frames[FrameIndex(index)]; }
	auto& Frames() noexcept { return m_frames; }

	void Initialize(auto initialize)
	{
		for (std::uint32_t frame = 0; frame < m_frames.size(); ++frame)
		{
			for (std::size_t queue = 0; queue < RhiQueueTypeCount; ++queue)
			{
				auto& slots = m_frames[frame][queue].Slots;
				for (std::uint32_t index = 0; index < slots.size(); ++index)
				{
					auto& slot = slots[index];
					slot.FrameSlot = frame;
					slot.ContextIndex = index;
					slot.QueueType = static_cast<ERhiQueueType>(queue);
					initialize(slot);
				}
			}
		}
	}

	Slot* FindAvailable(ERhiQueueType queue, std::uint32_t frame) noexcept
	{
		for (auto& slot : Frame(frame)[RhiQueueTypeToIndex(queue)].Slots)
		{
			if (slot.State == CommandRecordingSlot::Status::Available)
			{
				return &slot;
			}
		}
		return nullptr;
	}

	void CompleteSubmission(std::span<Slot* const> slots, RhiSubmissionToken token) noexcept
	{
		for (auto* slot : slots)
		{
			slot->CommandList->ResolveTrackedResources(token);
			slot->State = CommandRecordingSlot::Status::Submitted;
			if (token.IsValid())
			{
				assert(token.Queue == slot->QueueType);
				Frame(slot->FrameSlot)[RhiQueueTypeToIndex(slot->QueueType)].RetirementToken = token;
			}
		}
	}

private:
	std::vector<std::array<Queue, RhiQueueTypeCount>> m_frames;
};
