#pragma once

#include "Commands/RhiCommandRecordingLease.h"

#include <optional>
#include <span>

class RhiCommandRecordingLeaseAccess final
{
public:
	using Initialization = RhiCommandRecordingLease::BackendRecording;

	static RhiCommandRecordingLease Create(const Initialization& initialization) noexcept;
	static std::optional<ERhiQueueType> AdmitBatch(std::span<const RhiCommandRecordingLease> leases, const void* recordingContext, std::size_t capacity) noexcept;
	static void* CloseAndTakeSlot(RhiCommandRecordingLease& lease) noexcept;
};
