// Owns GPU crash reporting from before device creation until the device is gone.

#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include "Core/Public/Diagnostics/Error.h"

#include "Diagnostics/ExternalToolActivity.h"

#include <format>
#include <nlohmann/json.hpp>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrash, "RHI.GpuCrash");

static std::atomic<GpuCrashSession*> g_gpuCrashSession{nullptr};
static std::atomic_flag g_gpuCrashSessionClaimed;

RhiGpuCrash::RhiGpuCrash(RhiBackendApi api, const RhiGpuCrashPaths& paths)
{
	const bool bTestAndSet = g_gpuCrashSessionClaimed.test_and_set(std::memory_order_relaxed);
	if (bTestAndSet)
	{
		throw Diagnostics::Error("GPU crash collection permits one session per process.");
	}

	// Callbacks and their DLL have no documented join barrier. Retain the anchor.
	g_gpuCrashSession.store(new GpuCrashSession(api, paths), std::memory_order_release);
}

RhiGpuCrash::~RhiGpuCrash()
{
	GpuCrashSession::Current()->Finish();
}

bool RhiRequiresBaselineDiagnosticScopes() noexcept
{
	const bool bRhiRequiresBaselineDiagnosticScopes = GpuCrashSession::Current() != nullptr;
	return bRhiRequiresBaselineDiagnosticScopes;
}

GpuCrashSession::GpuCrashSession(RhiBackendApi api, const RhiGpuCrashPaths& paths)
{
	const bool bToolActive = ExternalToolActivity::HasGraphicsCapture() || ExternalToolActivity::HasTrace();
	if (bToolActive)
	{
		throw Diagnostics::Error("Aftermath and injected capture/trace tools require separate launches.");
	}

	const auto timestamp = std::chrono::system_clock::now().time_since_epoch().count();
	const auto currentProcessId = GetCurrentProcessId();
	m_incidentId = std::format("{}-{}", currentProcessId, timestamp);

	auto identity = ResolveGpuCrashLaunchIdentity(api, paths, m_shaderFilesLock);

	m_aftermath.LoadStagedRuntime();

	const auto outputRoot = paths.UserStateRoot / "Crashes" / "GpuCrash";
	m_sink = std::make_unique<GpuCrashIncidentSink>(outputRoot, m_incidentId, std::move(identity));

	const AftermathCrashCallbacks callbacks{.Dump = DumpCallback, .ShaderDebug = DebugCallback, .Describe = DescriptionCallback, .ResolveMarker = MarkerCallback, .User = this};
	m_aftermath.Enable(api, callbacks);
}

GpuCrashSession::~GpuCrashSession() = default;

GpuCrashSession* GpuCrashSession::Current() noexcept
{
	auto current = g_gpuCrashSession.load(std::memory_order_acquire);
	return current;
}

bool GpuCrashSession::BeginLoss() noexcept
{
	const bool bExchange = m_bLossClaimed.exchange(true);
	if (bExchange)
	{
		return false;
	}

	m_lossDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	return true;
}

void GpuCrashSession::Finish(std::int64_t nativeFailure) noexcept
{
	std::call_once(m_settleOnce, [this, nativeFailure] { Settle(nativeFailure); });
}

void GpuCrashSession::Settle(std::int64_t nativeFailure) noexcept
{
	const bool bLoss = nativeFailure != 0;
	const auto deadline = bLoss ? m_lossDeadline : std::chrono::steady_clock::now() + std::chrono::seconds(10);
	const bool bFinished = bLoss && m_aftermath.WaitForDump(deadline);

	const bool bDisable = m_aftermath.Disable();
	if (!bDisable)
	{
		Incomplete();
	}

	// Reserve time to persist the terminal record even if the SDK used its full budget.
	const bool bTimedOut = bLoss && std::chrono::steady_clock::now() >= deadline;
	const auto writerDeadline = bLoss ? deadline + std::chrono::seconds(2) : deadline;
	const bool bSettled = m_sink->Finish(nativeFailure, bFinished, bTimedOut, writerDeadline);
	if (!bSettled)
	{
		SPDLOG_LOGGER_ERROR(LogGpuCrash, "GPU crash artifacts may be incomplete because the writer did not settle.");
	}

	// Late SDK callbacks retain a valid anchor. The writer has closed admission.
	m_shaderFilesLock.reset();
}
