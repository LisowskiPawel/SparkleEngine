#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <cstdint>

class CommandRecordingSlot;
class RenderCommandList;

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

	ERhiQueueType GetQueueType() const noexcept;

	bool IsValid() const noexcept { return m_slot != nullptr; }

	RenderCommandList& GetCommandList() noexcept;
	void Close() noexcept;

private:
	friend class CommandRecordingContext;

	explicit RhiCommandRecordingLease(CommandRecordingSlot& slot) noexcept;

	CommandRecordingSlot* m_slot = nullptr;
};
