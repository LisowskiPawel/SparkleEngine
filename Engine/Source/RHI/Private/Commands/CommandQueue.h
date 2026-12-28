// What every backend's GPU queue shares: the submissions it has made and whether the GPU has finished them.

#pragma once

#include "Core/Public/Threading/ThreadOwnership.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <array>
#include <cstdint>
#include <source_location>
#include <span>

class CommandQueue
{
public:
	virtual ~CommandQueue() noexcept;

	CommandQueue(const CommandQueue&) = delete;
	CommandQueue& operator=(const CommandQueue&) = delete;
	CommandQueue(CommandQueue&&) = delete;
	CommandQueue& operator=(CommandQueue&&) = delete;

	RhiQueueType GetQueueType() const noexcept { return m_queueType; }

	// Starts closed command lists on the GPU once the submissions of other queues that waits names have finished.
	RhiSubmissionToken Submit(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits) noexcept;
	bool HasSubmitted(std::uint64_t submissionValue) const noexcept;
	RhiSubmissionToken GetLastSubmittedToken() const noexcept;
	bool IsSubmissionComplete(std::uint64_t submissionValue) const noexcept;
	virtual std::uint64_t GetCompletedSubmissionValue() const noexcept = 0;

	// Blocks the calling thread until the GPU has finished the submission.
	void WaitForSubmission(std::uint64_t submissionValue) noexcept;

	// Also covers presentation, which has no submission value of its own.
	virtual void WaitForIdle() noexcept = 0;

protected:
	explicit CommandQueue(RhiQueueType queueType) noexcept;

	void AssertOwner(std::source_location location = std::source_location::current()) const noexcept;

	// Submission values count up from one.
	RhiSubmissionToken RecordSubmission(std::uint64_t submittedValue) noexcept;

private:
	virtual void SubmitNative(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits, std::uint64_t submissionValue) noexcept = 0;

	// Called only for a value that was submitted and has not completed.
	virtual void WaitForNativeSubmission(std::uint64_t submissionValue) noexcept = 0;

	Threading::OwnerThread m_owner{"RHI command queue"};
	const RhiQueueType m_queueType;
	std::uint64_t m_lastSubmittedValue = 0;
};

// The queues of one device, in the order of RhiQueueType.
using CommandQueues = std::array<CommandQueue*, RhiQueueTypeCount>;
