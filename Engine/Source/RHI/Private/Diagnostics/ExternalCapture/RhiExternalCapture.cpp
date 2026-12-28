// Follows a frame capture from the user's request to the file that the external tool writes.

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <chrono>
#include <format>
#include <mutex>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_externalCaptureLogger, "RHI.ExternalCapture");

class RhiExternalCaptureState final
{
public:
	// Request state and its display snapshot share one lock.
	mutable std::mutex Mutex;
	ExternalCaptureSnapshot Snapshot;
	std::chrono::steady_clock::time_point Deadline;
	std::uint64_t RequestId = 0;
	std::uint64_t ContextToken = 0;
	bool bArmed = false;
	bool bClosed = false;

	// Native capture belongs to the render consumer and runs outside the lock.
	std::unique_ptr<ExternalCaptureAdapter> Adapter;
	std::filesystem::path ArtifactRoot;
	ExternalCaptureNativeTarget Target;
	std::uint64_t ActiveRequestId = 0;

	void ExpireRequest()
	{
		if (Snapshot.State == ExternalCaptureState::Queued && std::chrono::steady_clock::now() >= Deadline)
		{
			Snapshot.State = ExternalCaptureState::Failed;
			Snapshot.Message = "No eligible frame arrived within the five-second arm deadline.";
		}
	}

	std::uint64_t ClaimArmedFrame()
	{
		std::lock_guard lock(Mutex);
		ExpireRequest();
		if (Snapshot.State != ExternalCaptureState::Queued || !bArmed)
		{
			return 0;
		}

		// Claim before native Begin: an arm timeout cannot release a live native lease.
		bArmed = false;
		Snapshot.State = ExternalCaptureState::Capturing;
		Snapshot.Message = "Native capture pending; no artifact is confirmed yet.";
		return RequestId;
	}

	// Does nothing once the request has left the expected state.
	void MoveRequest(std::uint64_t requestId, ExternalCaptureState expected, ExternalCaptureState next, std::string message, std::string artifact = {})
	{
		std::lock_guard lock(Mutex);
		if (RequestId == requestId && Snapshot.State == expected)
		{
			Snapshot.State = next;
			Snapshot.Message = std::move(message);
			Snapshot.ArtifactPath = std::move(artifact);
		}
	}
};

static std::filesystem::path CreateCaptureArtifactPath(const std::filesystem::path& root, std::uint64_t requestId)
{
	std::filesystem::create_directories(root);

	const auto timestamp = std::chrono::system_clock::now().time_since_epoch().count();
	return root / std::format("capture-{}-{}-{}", GetCurrentProcessId(), timestamp, requestId);
}

RhiExternalCapture::RhiExternalCapture(RhiBackendApi api, ExternalCaptureProvider provider, const std::filesystem::path& userStateRoot) :
	m_state(std::make_unique<RhiExternalCaptureState>())
{
	auto& state = *m_state;
	state.ArtifactRoot = userStateRoot / "Captures" / "ExternalCapture";
	state.Snapshot.Provider = provider;
	state.Adapter = CreateExternalCaptureAdapter(api, provider, state.ArtifactRoot, state.Snapshot.Message);
}

RhiExternalCapture::~RhiExternalCapture() noexcept = default;

void RhiExternalCapture::Bind(void* root, void* window) noexcept
{
	std::lock_guard lock(m_state->Mutex);
	m_state->Target = {root, window};
	const bool bBound = root != nullptr && window != nullptr;
	if (m_state->Adapter && bBound)
	{
		m_state->Snapshot.State = ExternalCaptureState::Ready;
		m_state->Snapshot.Message = "Capture the next host frame containing this viewport.";
	}
}

ExternalCaptureSnapshot RhiExternalCapture::Observe() const
{
	std::lock_guard lock(m_state->Mutex);
	m_state->ExpireRequest();
	return m_state->Snapshot;
}

std::uint64_t RhiExternalCapture::Reserve(std::uint64_t contextToken)
{
	auto& state = *m_state;
	std::lock_guard lock(state.Mutex);
	state.ExpireRequest();
	if (state.bClosed || !CanRequestExternalCapture(state.Snapshot.State))
	{
		return 0;
	}

	const auto id = state.RequestId + 1;
	if (id == 0)
	{
		Diagnostics::Fatal(g_externalCaptureLogger, __FILE__, __LINE__, "External capture request identity exhausted.");
	}

	state.Snapshot = {.Provider = state.Snapshot.Provider, .State = ExternalCaptureState::Queued, .Message = "Capture request queued."};
	state.RequestId = id;
	state.ContextToken = contextToken;
	state.bArmed = false;
	state.Deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	return id;
}

void RhiExternalCapture::Reject(std::uint64_t requestId, const char* reason) noexcept
{
	m_state->MoveRequest(requestId, ExternalCaptureState::Queued, ExternalCaptureState::Failed, reason);
}

void RhiExternalCapture::Arm(std::uint64_t requestId, std::uint64_t availableContextToken) noexcept
{
	auto& state = *m_state;
	std::lock_guard lock(state.Mutex);
	state.ExpireRequest();
	if (state.RequestId != requestId || state.Snapshot.State != ExternalCaptureState::Queued)
	{
		return;
	}
	if (availableContextToken == 0 || availableContextToken != state.ContextToken)
	{
		state.Snapshot.State = ExternalCaptureState::Failed;
		state.Snapshot.Message = "The requested viewport generation is stale. Wait for its current output and retry.";
		return;
	}
	state.bArmed = true;
}

void RhiExternalCapture::BeginFrame() noexcept
{
	auto& state = *m_state;
	const auto requestId = state.ClaimArmedFrame();
	if (requestId == 0)
	{
		return;
	}

	try
	{
		std::string failure;
		const auto artifact = CreateCaptureArtifactPath(state.ArtifactRoot, requestId);
		if (!state.Adapter->Begin(state.Target, artifact, failure))
		{
			state.MoveRequest(requestId, ExternalCaptureState::Capturing, ExternalCaptureState::Failed, std::move(failure));
			return;
		}

		state.ActiveRequestId = requestId;
	}
	catch (const std::exception& error)
	{
		state.MoveRequest(requestId, ExternalCaptureState::Capturing, ExternalCaptureState::Quarantined, error.what());
	}
}

void RhiExternalCapture::EndFrame() noexcept
{
	auto& state = *m_state;
	const auto requestId = std::exchange(state.ActiveRequestId, 0);
	if (requestId == 0)
	{
		return;
	}

	try
	{
		auto result = state.Adapter->End(state.Target);
		state.MoveRequest(requestId, ExternalCaptureState::Capturing, result.State, std::move(result.Message), Strings::ToNarrow(result.Artifact.native()));
	}
	catch (const std::exception& error)
	{
		state.MoveRequest(requestId, ExternalCaptureState::Capturing, ExternalCaptureState::Quarantined, error.what());
	}
}

void RhiExternalCapture::InvalidateTarget(std::uint64_t currentContextToken) noexcept
{
	auto& state = *m_state;
	std::lock_guard lock(state.Mutex);
	state.ExpireRequest();
	if (currentContextToken != 0 && currentContextToken == state.ContextToken)
	{
		return;
	}
	if (state.Snapshot.State == ExternalCaptureState::Queued)
	{
		state.Snapshot.State = ExternalCaptureState::Failed;
		state.Snapshot.Message = "The host presentation target changed before capture started.";
	}
	else if (state.Snapshot.State == ExternalCaptureState::Capturing)
	{
		state.Snapshot.State = ExternalCaptureState::Quarantined;
		state.Snapshot.Message = "Presentation changed during native capture. Restart before another capture.";
	}
}

void RhiExternalCapture::Shutdown() noexcept
{
	std::lock_guard lock(m_state->Mutex);
	m_state->bClosed = true;
	if (m_state->Snapshot.State == ExternalCaptureState::Queued)
	{
		m_state->Snapshot.State = ExternalCaptureState::Failed;
		m_state->Snapshot.Message = "Editor closed before capture started.";
	}
}
