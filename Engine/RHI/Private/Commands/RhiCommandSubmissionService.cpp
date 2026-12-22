#include "PCH.h"

#include "Commands/RhiCommandSubmissionService.h"

RhiCommandSubmissionService::~RhiCommandSubmissionService() noexcept = default;

RhiSubmissionToken RhiCommandSubmissionService::SubmitCurrentGraphicsCommandList() noexcept
{
	auto lease = TakeCurrentGraphicsCommandRecordingLease();
	if (!lease.IsValid())
	{
		return {};
	}
	return SubmitCommandRecordingBatch(std::span(&lease, 1));
}

RhiSubmissionState RhiCommandSubmissionService::CaptureLastSubmittedState() const noexcept
{
	RhiSubmissionState state;
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		state.MarkUsed(GetLastSubmittedToken(static_cast<ERhiQueueType>(queueIndex)));
	}
	return state;
}

bool RhiCommandSubmissionService::IsSubmissionStateComplete(const RhiSubmissionState& state) const noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto token = state.GetToken(static_cast<ERhiQueueType>(queueIndex));
		if (token.IsValid() && !IsSubmissionComplete(token))
		{
			return false;
		}
	}
	return true;
}
