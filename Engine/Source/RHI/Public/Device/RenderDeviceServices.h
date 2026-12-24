#pragma once

#include "RHI/Public/Commands/RhiCommandSubmissionService.h"
#include "RHI/Public/RHIAPI.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <cstdint>
#include <memory>
#include <source_location>

class Window;
class RenderHardwareInterface;
class RhiImGuiRenderer;
class RhiExternalCapture;
struct RhiCapabilities;
struct RhiDeviceLaunch;

class SPARKLE_RHI_API RenderDeviceServices : public RhiCommandSubmissionService
{
public:
	static std::unique_ptr<RenderDeviceServices> Create(Window& window, const RhiDeviceLaunch& launch) noexcept;

	~RenderDeviceServices() noexcept override;

	RenderDeviceServices(const RenderDeviceServices&) = delete;
	RenderDeviceServices& operator=(const RenderDeviceServices&) = delete;
	RenderDeviceServices(RenderDeviceServices&&) = delete;
	RenderDeviceServices& operator=(RenderDeviceServices&&) = delete;

	const RhiCapabilities& GetCapabilities() const noexcept;
	virtual RenderHardwareInterface& GetRenderHardwareInterface() noexcept = 0;
	virtual const RenderHardwareInterface& GetRenderHardwareInterface() const noexcept = 0;
	RhiImGuiRenderer& GetImGuiRenderer() noexcept;
	RenderCommandList& GetCurrentGraphicsCommandList() noexcept final;
	RenderCommandList& BeginCurrentGraphicsCommandList() noexcept final;
	RhiCommandRecordingLease TakeCurrentGraphicsCommandRecordingLease() noexcept final;
	void SettleForShutdown() noexcept;
	void ResizeSwapChain() noexcept;
	[[nodiscard]] bool BeginFrame(std::uint64_t frameId) noexcept;
	void SubmitFrame(std::uint64_t frameId) noexcept;
	virtual void AdvanceFrameInFlight() noexcept = 0;

protected:
	RenderDeviceServices() noexcept = default;
	void AssertOwner(std::source_location location = std::source_location::current()) const noexcept;
	// Release the lease while the backend command slots still exist.
	void DiscardCurrentGraphicsRecording() noexcept;
	void RetireFrameDescriptors(std::uint32_t frameIndex) noexcept;

private:
	virtual void BindExternalCapture(RhiExternalCapture& capture) noexcept;
	virtual void SettleNativeDevice() noexcept = 0;
	virtual void ResizeNativeSwapChain() noexcept = 0;
	virtual bool BeginNativeFrame(std::uint64_t frameId) noexcept = 0;
	virtual void SubmitNativeFrame(std::uint64_t frameId) noexcept = 0;

	Threading::OwnerThread m_owner{"RenderDeviceServices"};
	RhiCommandRecordingLease m_currentGraphicsRecording;
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	RhiExternalCapture* m_externalCapture = nullptr;
	#endif
};
