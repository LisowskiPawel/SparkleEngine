#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <span>

class RenderCommandList;

class SPARKLE_RHI_API RhiCommandSubmissionService
{
public:
	virtual ~RhiCommandSubmissionService() noexcept;
	RhiCommandSubmissionService(const RhiCommandSubmissionService&) = delete;
	RhiCommandSubmissionService& operator=(const RhiCommandSubmissionService&) = delete;
	RhiCommandSubmissionService(RhiCommandSubmissionService&&) = delete;
	RhiCommandSubmissionService& operator=(RhiCommandSubmissionService&&) = delete;

	virtual void PrepareCommandRecording() noexcept = 0;
	virtual RenderCommandList& GetCurrentGraphicsCommandList() noexcept = 0;
	virtual RenderCommandList& BeginCurrentGraphicsCommandList() noexcept = 0;
	virtual RhiCommandRecordingLease AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner = RhiCommandRecordingOwner::Coordinator) noexcept = 0;
	virtual RhiCommandRecordingLease TakeCurrentGraphicsCommandRecordingLease() noexcept = 0;
	virtual RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits = {}) noexcept = 0;
	virtual void QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept = 0;
	virtual bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept = 0;
	virtual RhiSubmissionToken GetLastSubmittedToken(ERhiQueueType queueType) const noexcept = 0;

	RhiSubmissionToken SubmitCurrentGraphicsCommandList() noexcept;
	RhiSubmissionState CaptureLastSubmittedState() const noexcept;
	bool IsSubmissionStateComplete(const RhiSubmissionState& state) const noexcept;

protected:
	RhiCommandSubmissionService() noexcept = default;
};
