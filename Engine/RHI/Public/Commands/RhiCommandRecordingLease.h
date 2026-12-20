#pragma once

#include "../RHIAPI.h"
#include "RhiQueue.h"

#include <cstdint>

class RenderCommandList;
class RhiCommandRecordingLeaseAccess;

struct RhiCommandRecordingOwner final
{
	static constexpr std::uint32_t CoordinatorPartitionIndex = ~0u;

	std::uint32_t PartitionIndex = CoordinatorPartitionIndex;
	std::uint64_t TaskIdentity = 0;

	constexpr bool IsCoordinator() const noexcept { return PartitionIndex == CoordinatorPartitionIndex; }
};

class SPARKLE_RHI_API RhiCommandRecordingLease final
{
public:
	RhiCommandRecordingLease() noexcept;
	~RhiCommandRecordingLease() noexcept;

	RhiCommandRecordingLease(const RhiCommandRecordingLease&) = delete;
	RhiCommandRecordingLease& operator=(const RhiCommandRecordingLease&) = delete;
	RhiCommandRecordingLease(RhiCommandRecordingLease&& other) noexcept;
	RhiCommandRecordingLease& operator=(RhiCommandRecordingLease&& other) noexcept;

	ERhiQueueType GetQueueType() const noexcept { return m_recording.QueueType; }

	bool IsValid() const noexcept { return m_recording.CommandList != nullptr; }

	bool IsClosed() const noexcept { return m_bClosed; }

	RenderCommandList& GetCommandList() noexcept;
	void Close() noexcept;

private:
	friend class RhiCommandRecordingLeaseAccess;

	struct BackendRecording final
	{
		void* BackendState = nullptr;
		RenderCommandList* CommandList = nullptr;
		ERhiQueueType QueueType = ERhiQueueType::Graphics;
		std::uint32_t FrameSlot = 0;
		std::uint32_t ContextIndex = 0;
		RhiCommandRecordingOwner Owner = {};
		void (*Begin)(void*) noexcept = nullptr;
		void (*Close)(void*) noexcept = nullptr;
		void (*Release)(void*) noexcept = nullptr;
	};

	void Release() noexcept;
	void BeginRecording() noexcept;

	BackendRecording m_recording{};
	bool m_bClosed = false;
};
