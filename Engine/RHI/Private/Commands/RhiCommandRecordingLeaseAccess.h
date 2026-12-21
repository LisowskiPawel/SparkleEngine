#pragma once

#include "Commands/RhiCommandRecordingLease.h"

#include <optional>
#include <span>

class RhiCommandRecordingLeaseAccess final
{
public:
	using Initialization = RhiCommandRecordingLease::BackendRecording;

	static RhiCommandRecordingLease Create(const Initialization& initialization) noexcept;

	template <auto Begin, auto Close, auto Release, typename Slot>
	static RhiCommandRecordingLease CreateForSlot(Slot& slot) noexcept
	{
		return Create({
			.RecordingContext = slot.Owner,
			.BackendState = &slot,
			.CommandList = slot.CommandList.get(),
			.QueueType = slot.QueueType,
			.Begin = &InvokeSlot<Begin, Slot>,
			.Close = &InvokeSlot<Close, Slot>,
			.Release = &InvokeSlot<Release, Slot>
		});
	}

	static std::optional<ERhiQueueType> AdmitBatch(std::span<const RhiCommandRecordingLease> leases, const void* recordingContext, std::size_t capacity) noexcept;
	static void* CloseAndTakeSlot(RhiCommandRecordingLease& lease) noexcept;

private:
	template <auto Operation, typename Slot> static void InvokeSlot(void* state) noexcept
	{
		auto& slot = *static_cast<Slot*>(state);
		(slot.Owner->*Operation)(slot);
	}
};
