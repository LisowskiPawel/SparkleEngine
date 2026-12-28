// What every backend's GPU queue shares: the submissions it has made and whether the GPU has finished them.

#include "Commands/CommandQueue.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <cassert>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_commandQueueLogger, "RHI.Queue");

CommandQueue::CommandQueue(RhiQueueType queueType) noexcept :
	m_queueType(queueType)
{
}

CommandQueue::~CommandQueue() noexcept = default;

void CommandQueue::AssertOwner(std::source_location location) const noexcept
{
	m_owner.AssertAccess(location);
}

RhiSubmissionToken CommandQueue::Submit(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits) noexcept
{
	AssertOwner();
	if (commandLists.empty())
	{
		Diagnostics::Fatal(g_commandQueueLogger, __FILE__, __LINE__, "Submit called without a command list");
	}

	const std::uint64_t submissionValue = m_lastSubmittedValue + 1;
	SubmitNative(commandLists, waits, submissionValue);
	return RecordSubmission(submissionValue);
}

bool CommandQueue::HasSubmitted(std::uint64_t submissionValue) const noexcept
{
	AssertOwner();
	return submissionValue != 0 && submissionValue <= m_lastSubmittedValue;
}

RhiSubmissionToken CommandQueue::GetLastSubmittedToken() const noexcept
{
	AssertOwner();
	return RhiSubmissionToken{.Queue = m_queueType, .Value = m_lastSubmittedValue};
}

bool CommandQueue::IsSubmissionComplete(std::uint64_t submissionValue) const noexcept
{
	AssertOwner();
	return submissionValue == 0 || GetCompletedSubmissionValue() >= submissionValue;
}

void CommandQueue::WaitForSubmission(std::uint64_t submissionValue) noexcept
{
	if (IsSubmissionComplete(submissionValue))
	{
		return;
	}
	if (!HasSubmitted(submissionValue))
	{
		Diagnostics::Fatal(g_commandQueueLogger, __FILE__, __LINE__, "CPU wait rejected an unsubmitted value");
	}
	WaitForNativeSubmission(submissionValue);
}

RhiSubmissionToken CommandQueue::RecordSubmission(std::uint64_t submittedValue) noexcept
{
	AssertOwner();
	assert(submittedValue == m_lastSubmittedValue + 1);
	m_lastSubmittedValue = submittedValue;
	return RhiSubmissionToken{.Queue = m_queueType, .Value = submittedValue};
}
