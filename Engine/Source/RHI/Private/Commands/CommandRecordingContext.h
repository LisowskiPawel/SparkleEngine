#pragma once

#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

inline constexpr std::uint64_t CommandRecordingUploadPageBytes = 256 * 1024;

// One reusable native command list with the memory that its recording consumes.
class CommandRecordingSlot
{
public:
	virtual ~CommandRecordingSlot() noexcept;

	CommandRecordingSlot(const CommandRecordingSlot&) = delete;
	CommandRecordingSlot& operator=(const CommandRecordingSlot&) = delete;
	CommandRecordingSlot(CommandRecordingSlot&&) = delete;
	CommandRecordingSlot& operator=(CommandRecordingSlot&&) = delete;

	ERhiQueueType GetQueueType() const noexcept { return m_queueType; }

	RenderCommandList& BeginRecording() noexcept;
	void Close() noexcept;
	void Release() noexcept;

protected:
	explicit CommandRecordingSlot(std::size_t ordinal) noexcept;

	virtual void BeginNative() noexcept = 0;
	virtual void CloseNative() noexcept = 0;
	virtual void ResetNative() noexcept = 0;
	std::string MakeDebugName(std::string_view object) const;
	[[noreturn]] void Fail(std::string_view operation) const noexcept;

	std::unique_ptr<RenderCommandList> m_commandList;

private:
	friend class CommandRecordingContext;

	enum class Status : std::uint8_t
	{
		Available,
		Recording,
		Closed,
		Submitted,
	};

	void Reset() noexcept;

	const std::uint32_t m_frameSlot;
	const std::uint32_t m_contextIndex;
	const ERhiQueueType m_queueType;
	Status m_status = Status::Available;
	std::thread::id m_recordingThread;
};

// Owns the slots of every frame and queue. A queue token retires a slot before its reuse.
class CommandRecordingContext
{
public:
	virtual ~CommandRecordingContext() noexcept;

	CommandRecordingContext(const CommandRecordingContext&) = delete;
	CommandRecordingContext& operator=(const CommandRecordingContext&) = delete;
	CommandRecordingContext(CommandRecordingContext&&) = delete;
	CommandRecordingContext& operator=(CommandRecordingContext&&) = delete;

	void BeginFrame(std::uint32_t frameIndex) noexcept;
	RhiCommandRecordingLease Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept;
	std::optional<ERhiQueueType> AdmitBatch(std::span<const RhiCommandRecordingLease> leases) const noexcept;

protected:
	static constexpr std::size_t SlotsPerFrameQueue = 8;
	static constexpr std::size_t SlotsPerFrame = SlotsPerFrameQueue * RhiQueueTypeCount;
	using SlotBatch = std::array<CommandRecordingSlot*, SlotsPerFrameQueue>;

	explicit CommandRecordingContext(std::uint32_t maximumFramesInFlight);

	SlotBatch CloseBatch(std::span<RhiCommandRecordingLease> leases) noexcept;
	void CompleteBatch(std::span<CommandRecordingSlot* const> slots, RhiSubmissionToken token) noexcept;
	void DestroySlots() noexcept;
	virtual void WaitForSubmission(RhiSubmissionToken token) noexcept = 0;

	std::vector<std::unique_ptr<CommandRecordingSlot>> m_slots;

private:
	friend class CommandRecordingSlot;

	void WaitForFrame(RhiSubmissionState& frame) noexcept;

	Threading::OwnerThread m_owner{"RHI command recording coordinator"};
	std::vector<RhiSubmissionState> m_frameRetirements;
};
