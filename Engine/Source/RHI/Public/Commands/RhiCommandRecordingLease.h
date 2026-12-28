// Gives one thread exclusive use of a recording slot and returns the slot when the lease ends.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <cstddef>
#include <cstdint>

class CommandRecordingSlot;
class RhiCommandList;

// How many leases one queue can give out in one frame. Asking for more is fatal.
constexpr std::size_t RhiRecordingLeasesPerFrameQueue = 8;

enum class RhiCommandRecordingOwner : std::uint8_t
{
	Coordinator,
	Worker,
};

class SPARKLE_RHI_API RhiCommandRecordingLease final
{
public:
	RhiCommandRecordingLease() noexcept = default;
	~RhiCommandRecordingLease() noexcept;

	RhiCommandRecordingLease(const RhiCommandRecordingLease&) = delete;
	RhiCommandRecordingLease& operator=(const RhiCommandRecordingLease&) = delete;
	RhiCommandRecordingLease(RhiCommandRecordingLease&& other) noexcept;
	RhiCommandRecordingLease& operator=(RhiCommandRecordingLease&& other) noexcept;

	RhiQueueType GetQueueType() const noexcept;

	bool IsValid() const noexcept
	{
		const bool bValid = m_slot != nullptr;
		return bValid;
	}

	RhiCommandList& GetCommandList() noexcept;
	void Close() noexcept;

private:
	friend class CommandRecordingContext;

	explicit RhiCommandRecordingLease(CommandRecordingSlot& slot) noexcept;

	CommandRecordingSlot* m_slot = nullptr;
};
