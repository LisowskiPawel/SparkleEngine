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

	ERhiQueueType GetQueueType() const noexcept { return m_queueType; }

	bool IsValid() const noexcept { return m_commandList != nullptr; }

	bool IsClosed() const noexcept { return m_bClosed; }

	RenderCommandList& GetCommandList() noexcept;
	void Close() noexcept;

private:
	friend class RhiCommandRecordingLeaseAccess;

	using BeginFunction = void (*)(void*) noexcept;
	using CloseFunction = void (*)(void*) noexcept;
	using ReleaseFunction = void (*)(void*) noexcept;

	void Reset() noexcept;
	void Release() noexcept;
	void MoveFrom(RhiCommandRecordingLease& other) noexcept;
	void BeginRecording() noexcept;

	void* m_backendState = nullptr;
	RenderCommandList* m_commandList = nullptr;
	BeginFunction m_begin = nullptr;
	CloseFunction m_close = nullptr;
	ReleaseFunction m_release = nullptr;
	ERhiQueueType m_queueType = ERhiQueueType::Graphics;
	std::uint32_t m_frameSlot = 0;
	std::uint32_t m_contextIndex = 0;
	RhiCommandRecordingOwner m_owner = {};
	bool m_bClosed = false;
};
