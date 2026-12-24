#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <atomic>
#include <cassert>

class RhiRecordingResourceLifetime final
{
public:
	void SetParent(RhiRecordingResourceLifetime& parent) noexcept
	{
		m_parent = &parent;
	}

	RhiRecordingResourceLifetime* Retain() noexcept
	{
		if (m_parent != nullptr)
		{
			m_parent->Retain();
		}
		m_recordingReferences.fetch_add(1, std::memory_order_relaxed);
		return this;
	}

	void Release(RhiSubmissionToken submission = {}) noexcept
	{
		// Workers can release read views without a submission. Queue owners publish submitted use.
		if (submission.Value != 0)
		{
			m_lastUse.MarkUsed(submission);
		}
		if (m_parent != nullptr)
		{
			m_parent->Release(submission);
		}
		const auto previous = m_recordingReferences.fetch_sub(1, std::memory_order_release);
		assert(previous != 0);
	}

	bool CanRetire(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) const noexcept
	{
		return m_recordingReferences.load(std::memory_order_acquire) == 0 && m_lastUse.IsComplete(completedValues);
	}

private:
	RhiRecordingResourceLifetime* m_parent = nullptr;
	RhiSubmissionState m_lastUse;
	std::atomic<std::uint32_t> m_recordingReferences = 0;
};
