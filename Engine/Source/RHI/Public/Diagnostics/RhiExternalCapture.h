// Follows a frame capture from the user's request to the file that the external tool writes.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

enum class ExternalCaptureState : std::uint8_t
{
	Unavailable,
	Ready,
	Queued,
	Capturing,
	Completed,
	Failed,
	Quarantined
};

constexpr bool CanRequestExternalCapture(ExternalCaptureState state) noexcept
{
	const bool bReadyOrCompleted = state == ExternalCaptureState::Ready || state == ExternalCaptureState::Completed;
	const bool bRequestExternalCapture = bReadyOrCompleted || state == ExternalCaptureState::Failed;
	return bRequestExternalCapture;
}

struct ExternalCaptureSnapshot final
{
	ExternalCaptureProvider Provider = ExternalCaptureProvider::None;
	ExternalCaptureState State = ExternalCaptureState::Unavailable;
	std::string ArtifactPath;
	std::string Message;
};

class RhiExternalCaptureState;

// Pre-device bootstrap and the native activity lease. The owner must outlive its
// device. SDK modules retain their process-lifetime hooks even after this owner dies.
class SPARKLE_RHI_API RhiExternalCapture final
{
public:
	// Captures are written beneath userStateRoot.
	RhiExternalCapture(RhiBackendApi api, ExternalCaptureProvider provider, const std::filesystem::path& userStateRoot);
	~RhiExternalCapture() noexcept;
	RhiExternalCapture(const RhiExternalCapture&) = delete;
	RhiExternalCapture& operator=(const RhiExternalCapture&) = delete;

	ExternalCaptureSnapshot Observe() const;
	std::uint64_t Reserve(std::uint64_t contextToken);
	void Reject(std::uint64_t requestId, const char* reason) noexcept;
	void Arm(std::uint64_t requestId, std::uint64_t availableContextToken) noexcept;

	void BeginFrame() noexcept;
	void EndFrame() noexcept;

	// A zero token invalidates every target, including on swap chain changes.
	void InvalidateTarget(std::uint64_t currentContextToken = 0) noexcept;
	void Shutdown() noexcept;

private:
	friend class RhiDeviceResources;
	void Bind(void* root, void* window) noexcept;
	std::unique_ptr<RhiExternalCaptureState> m_state;
};
