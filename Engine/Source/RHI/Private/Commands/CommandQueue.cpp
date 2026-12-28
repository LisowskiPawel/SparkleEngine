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
	const bool bCommandListsEmpty = commandLists.empty();
	if (bCommandListsEmpty)
	{
		Diagnostics::Fatal(g_commandQueueLogger, __FILE__, __LINE__, "Submit called without a command list");
	}

	const std::uint64_t submissionValue = m_lastSubmittedValue + 1;
	SubmitNative(commandLists, waits, submissionValue);

	auto rhiSubmissionToken = RecordSubmission(submissionValue);
	return rhiSubmissionToken;
}

bool CommandQueue::HasSubmitted(std::uint64_t submissionValue) const noexcept
{
	AssertOwner();
	const bool bSubmitted = submissionValue != 0 && submissionValue <= m_lastSubmittedValue;
	return bSubmitted;
}

RhiSubmissionToken CommandQueue::GetLastSubmittedToken() const noexcept
{
	AssertOwner();
	auto lastSubmittedToken = RhiSubmissionToken{.Queue = m_queueType, .Value = m_lastSubmittedValue};
	return lastSubmittedToken;
}

bool CommandQueue::IsSubmissionComplete(std::uint64_t submissionValue) const noexcept
{
	AssertOwner();
	const bool bSubmissionComplete = submissionValue == 0 || GetCompletedSubmissionValue() >= submissionValue;
	return bSubmissionComplete;
}

void CommandQueue::WaitForSubmission(std::uint64_t submissionValue) noexcept
{
	const bool bIsSubmissionComplete = IsSubmissionComplete(submissionValue);
	if (bIsSubmissionComplete)
	{
		return;
	}

	const bool bHasSubmitted = HasSubmitted(submissionValue);
	if (!bHasSubmitted)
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
	auto recordSubmission = RhiSubmissionToken{.Queue = m_queueType, .Value = submittedValue};
	return recordSubmission;
}
