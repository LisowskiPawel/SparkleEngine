// Owns the frame of one window on every backend: its recording, submission, presentation and the retirement of what it used.

#pragma once

#include "RHI/Public/Commands/RhiCommandListExecutor.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"
#include "RHI/Public/RHIAPI.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <array>
#include <cstdint>
#include <memory>
#include <source_location>
#include <span>

class CommandRecordingContext;
class GpuMemoryAllocator;
class GraphicsDevice;
class SwapChain;
class Window;
class DynamicRhi;
class RhiExternalCapture;
struct RhiDeviceDesc;
struct RhiTextureReadbackRequest;
class RhiTextureReadback;

class SPARKLE_RHI_API RhiDeviceResources : public RhiCommandListExecutor
{
public:
	static std::unique_ptr<RhiDeviceResources> Create(Window& window, const RhiDeviceDesc& launch) noexcept;

	~RhiDeviceResources() noexcept override;

	RhiDeviceResources(const RhiDeviceResources&) = delete;
	RhiDeviceResources& operator=(const RhiDeviceResources&) = delete;
	RhiDeviceResources(RhiDeviceResources&&) = delete;
	RhiDeviceResources& operator=(RhiDeviceResources&&) = delete;

	virtual DynamicRhi& GetDynamicRhi() noexcept = 0;
	virtual const DynamicRhi& GetDynamicRhi() const noexcept = 0;

	// Gives recording threads every resource and descriptor that exists now.
	void PrepareCommandRecording() noexcept final;
	RhiCommandList& GetCurrentGraphicsCommandList() noexcept final;
	RhiCommandList& BeginCurrentGraphicsCommandList() noexcept final;
	RhiCommandRecordingLease AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner = RhiCommandRecordingOwner::Coordinator) noexcept final;

	RhiSubmissionToken SubmitCurrentGraphicsCommandList() noexcept final;
	RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits = {}) noexcept final;

	// The next submission to waitQueue starts on the GPU only after executionToken has finished.
	void QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept final;
	bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept final;
	RhiSubmissionToken GetLastSubmittedToken(RhiQueueType queueType) const noexcept final;

	// Copies a texture to the CPU without stalling either side; null when the request cannot be read back.
	std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureReadbackRequest& request) noexcept;

	// Returns once the GPU has finished everything submitted so far.
	void WaitForIdle() noexcept;
	void SettleForShutdown() noexcept;
	void ResizeSwapChain() noexcept;
	[[nodiscard]] bool BeginFrame(std::uint64_t frameId) noexcept;
	void SubmitFrame(std::uint64_t frameId) noexcept;

	// Which of the frames in flight is being recorded; per-frame storage is indexed by it.
	std::uint32_t GetCurrentFrameIndex() const noexcept;
	void AdvanceFrameInFlight() noexcept;

protected:
	explicit RhiDeviceResources(const RhiDeviceDesc& desc) noexcept;
	void AssertOwner(std::source_location location = std::source_location::current()) const noexcept;

	// Release the lease while the backend command slots still exist.
	void DiscardCurrentGraphicsRecording() noexcept;

private:
	// The native object an external capture tool identifies the device by.
	virtual void* GetExternalCaptureRoot() noexcept;
	virtual const GraphicsDevice& GetDevice() const noexcept = 0;
	virtual CommandRecordingContext& GetCommandRecordingContext() noexcept = 0;
	virtual GpuMemoryAllocator& GetMemoryAllocator() noexcept = 0;
	virtual SwapChain& GetSwapChain() noexcept = 0;

	void BeginFrameRecording(std::uint64_t frameId) noexcept;

	// Submits the frame's last graphics commands behind everything the other queues were given.
	void SubmitFrameCommandList() noexcept;
	void NotifyFrameLatencyMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept;
	RhiSubmissionState TakeQueueWaits(RhiQueueType queueType, const RhiSubmissionState& waits) noexcept;

	Threading::OwnerThread m_owner{"RhiDeviceResources"};
	RhiInterposerHooks m_interposerHooks;
	RhiCommandRecordingLease m_currentGraphicsRecording;

	// Waits requested through QueueWait, held until the waiting queue's next submission.
	std::array<RhiSubmissionState, RhiQueueTypeCount> m_pendingQueueWaits;
	std::uint32_t m_currentFrameIndex = 0;
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	RhiExternalCapture* m_externalCapture = nullptr;
#endif
};
