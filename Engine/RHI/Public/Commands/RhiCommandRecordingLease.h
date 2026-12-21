#pragma once

#include "../RHIAPI.h"
#include "RhiQueue.h"

#include <cstdint>

class RenderCommandList;
class RhiCommandRecordingLeaseAccess;

enum class RhiCommandRecordingOwner : std::uint8_t
{
	Coordinator,
	Worker,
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

	RenderCommandList& GetCommandList() noexcept;
	void Close() noexcept;

private:
	friend class RhiCommandRecordingLeaseAccess;

	struct BackendRecording final
	{
		const void* RecordingContext = nullptr;
		void* BackendState = nullptr;
		RenderCommandList* CommandList = nullptr;
		ERhiQueueType QueueType = ERhiQueueType::Graphics;
		void (*Begin)(void*) noexcept = nullptr;
		void (*Close)(void*) noexcept = nullptr;
		void (*Release)(void*) noexcept = nullptr;
	};

	void Release() noexcept;
	void BeginRecording() noexcept;

	BackendRecording m_recording{};
	bool m_bClosed = false;
};
