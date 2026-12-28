// Decides when a released GPU resource may be destroyed: after recording has let go of it and its last submission has completed.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <atomic>
#include <cassert>

class RhiRecordingResourceLifetime final
{
public:
	void Retain() noexcept { m_recordingReferences.fetch_add(1, std::memory_order_relaxed); }

	void Release(RhiSubmissionToken submission = {}) noexcept
	{
		// Workers can release snapshots without a submission. Queue owners record submitted use.
		const bool bHasSubmissionValue = submission.Value != 0;
		if (bHasSubmissionValue)
		{
			m_lastUse.MarkUsed(submission);
		}
		[[maybe_unused]] const auto previous = m_recordingReferences.fetch_sub(1, std::memory_order_release);
		assert(previous != 0);
	}

	void MarkUsed(RhiSubmissionToken submission) noexcept { m_lastUse.MarkUsed(submission); }

	bool CanRetire(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) const noexcept
	{
		const bool bRetire = m_recordingReferences.load(std::memory_order_acquire) == 0 && m_lastUse.IsComplete(completedValues);
		return bRetire;
	}

private:
	RhiSubmissionState m_lastUse;
	std::atomic<std::uint32_t> m_recordingReferences = 0;
};
