#pragma once

#include "RHI/Public/Commands/RhiCommandListExecutor.h"
#include "RHI/Public/RHIAPI.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <cstdint>
#include <memory>
#include <source_location>

class Window;
class DynamicRhi;
class RhiExternalCapture;
struct RhiDeviceDesc;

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
	RhiCommandList& GetCurrentGraphicsCommandList() noexcept final;
	RhiCommandList& BeginCurrentGraphicsCommandList() noexcept final;
	RhiCommandRecordingLease TakeCurrentGraphicsCommandRecordingLease() noexcept final;
	void SettleForShutdown() noexcept;
	void ResizeSwapChain() noexcept;
	[[nodiscard]] bool BeginFrame(std::uint64_t frameId) noexcept;
	void SubmitFrame(std::uint64_t frameId) noexcept;
	virtual void AdvanceFrameInFlight() noexcept = 0;

protected:
	RhiDeviceResources() noexcept = default;
	void AssertOwner(std::source_location location = std::source_location::current()) const noexcept;
	// Release the lease while the backend command slots still exist.
	void DiscardCurrentGraphicsRecording() noexcept;
	void RetireFrameDescriptors(std::uint32_t frameIndex) noexcept;

private:
	// The native object an external capture tool identifies the device by.
	virtual void* GetExternalCaptureRoot() noexcept;
	virtual void SettleNativeDevice() noexcept = 0;
	virtual void ResizeNativeSwapChain() noexcept = 0;
	virtual bool BeginNativeFrame(std::uint64_t frameId) noexcept = 0;
	virtual void SubmitNativeFrame(std::uint64_t frameId) noexcept = 0;

	Threading::OwnerThread m_owner{"RhiDeviceResources"};
	RhiCommandRecordingLease m_currentGraphicsRecording;
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	RhiExternalCapture* m_externalCapture = nullptr;
	#endif
};
