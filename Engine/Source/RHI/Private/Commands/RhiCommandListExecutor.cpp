// Hands out command lists for recording and submits them to the GPU queues.

#include "RHI/Public/Commands/RhiCommandListExecutor.h"

RhiCommandListExecutor::~RhiCommandListExecutor() noexcept = default;

RhiSubmissionState RhiCommandListExecutor::CaptureLastSubmittedState() const noexcept
{
	RhiSubmissionState state;
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		state.MarkUsed(GetLastSubmittedToken(static_cast<RhiQueueType>(queueIndex)));
	}
	return state;
}

bool RhiCommandListExecutor::IsSubmissionStateComplete(const RhiSubmissionState& state) const noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto token = state.GetToken(static_cast<RhiQueueType>(queueIndex));
		if (token.IsValid() && !IsSubmissionComplete(token))
		{
			return false;
		}
	}
	return true;
}
