// Hands out command lists for recording and submits them to the GPU queues.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <span>

class RhiCommandList;

class SPARKLE_RHI_API RhiCommandListExecutor
{
public:
	virtual ~RhiCommandListExecutor() noexcept;
	RhiCommandListExecutor(const RhiCommandListExecutor&) = delete;
	RhiCommandListExecutor& operator=(const RhiCommandListExecutor&) = delete;
	RhiCommandListExecutor(RhiCommandListExecutor&&) = delete;
	RhiCommandListExecutor& operator=(RhiCommandListExecutor&&) = delete;

	virtual void PrepareCommandRecording() noexcept = 0;
	virtual RhiCommandList& GetCurrentGraphicsCommandList() noexcept = 0;
	virtual RhiCommandList& BeginCurrentGraphicsCommandList() noexcept = 0;
	virtual RhiCommandRecordingLease AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner = RhiCommandRecordingOwner::Coordinator) noexcept = 0;

	virtual RhiSubmissionToken SubmitCurrentGraphicsCommandList() noexcept = 0;
	virtual RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits = {}) noexcept = 0;

	virtual void QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept = 0;
	virtual bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept = 0;
	virtual RhiSubmissionToken GetLastSubmittedToken(RhiQueueType queueType) const noexcept = 0;

	RhiSubmissionState CaptureLastSubmittedState() const noexcept;
	bool IsSubmissionStateComplete(const RhiSubmissionState& state) const noexcept;

protected:
	RhiCommandListExecutor() noexcept = default;
};
