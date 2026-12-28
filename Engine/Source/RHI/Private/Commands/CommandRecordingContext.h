// The reusable command lists of every frame in flight, from the lease of a recording to the retirement of its submission.

#pragma once

#include "Commands/CommandQueue.h"
#include "Commands/RecordingUploadAllocator.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

enum class CommandRecordingStatus : std::uint8_t
{
	Available,
	Recording,
	Closed,
	Submitted
};

// One reusable native command list with the memory that its recording consumes.
class CommandRecordingSlot
{
public:
	virtual ~CommandRecordingSlot() noexcept;

	CommandRecordingSlot(const CommandRecordingSlot&) = delete;
	CommandRecordingSlot& operator=(const CommandRecordingSlot&) = delete;
	CommandRecordingSlot(CommandRecordingSlot&&) = delete;
	CommandRecordingSlot& operator=(CommandRecordingSlot&&) = delete;

	RhiQueueType GetQueueType() const noexcept { return m_queueType; }

	RhiCommandList& BeginRecording() noexcept;
	void Close() noexcept;
	void Release() noexcept;

protected:
	CommandRecordingSlot(std::size_t ordinal, GpuMemoryAllocator& memoryAllocator, std::uint64_t constantBufferAlignment);

	virtual void BeginNative() noexcept = 0;
	virtual void CloseNative() noexcept = 0;
	virtual void ResetNative() noexcept = 0;

	std::string MakeDebugName(std::string_view object) const;
	std::wstring MakeWideDebugName(std::string_view object) const;
	[[noreturn]] void Fail(std::string_view operation) const noexcept;

	const std::uint32_t m_frameSlot;
	const std::uint32_t m_contextIndex;
	const RhiQueueType m_queueType;
	RecordingUploadAllocator m_uploads;
	std::unique_ptr<RhiCommandList> m_commandList;

private:
	friend class CommandRecordingContext;

	void Reset() noexcept;

	CommandRecordingStatus m_status = CommandRecordingStatus::Available;
	std::thread::id m_recordingThread;
};

// Owns the slots of every frame and queue. A queue token retires a slot before its reuse.
class CommandRecordingContext
{
public:
	~CommandRecordingContext() noexcept;

	CommandRecordingContext(const CommandRecordingContext&) = delete;
	CommandRecordingContext& operator=(const CommandRecordingContext&) = delete;
	CommandRecordingContext(CommandRecordingContext&&) = delete;
	CommandRecordingContext& operator=(CommandRecordingContext&&) = delete;

	void BeginFrame(std::uint32_t frameIndex) noexcept;
	RhiCommandRecordingLease Acquire(RhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept;

	// True for leases of this context that all record for one queue and fit one submission.
	bool CanSubmit(std::span<const RhiCommandRecordingLease> leases) const noexcept;

	// Ends the recordings, submits them to their queue and takes the slots out of the leases.
	RhiSubmissionToken Submit(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept;

protected:
	static constexpr std::size_t SlotsPerFrame = RhiRecordingLeasesPerFrameQueue * RhiQueueTypeCount;

	CommandRecordingContext(const CommandQueues& queues, std::uint32_t maximumFramesInFlight);

	std::vector<std::unique_ptr<CommandRecordingSlot>> m_slots;

private:
	friend class CommandRecordingSlot;

	void RequireSubmitted(const RhiSubmissionState& waits) const noexcept;
	void WaitForFrame(RhiSubmissionState& frame) noexcept;

	Threading::OwnerThread m_owner{"RHI command recording coordinator"};
	const CommandQueues m_queues;
	std::vector<RhiSubmissionState> m_frameRetirements;
};
