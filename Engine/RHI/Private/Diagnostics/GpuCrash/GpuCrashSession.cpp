#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Identifiers/Uuid.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/ProductUserStatePaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Diagnostics/ExternalToolActivity.h"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrash, "RHI.GpuCrash");

static std::atomic<GpuCrashSession*> g_gpuCrashSession{nullptr};
static std::atomic_flag g_gpuCrashSessionClaimed;

RhiGpuCrash::RhiGpuCrash(ERhiBackendApi api, const RhiGpuCrashLaunch& launch)
{
	if (launch.Mode == RhiGpuCrashMode::Off)
	{
		return;
	}
	if (g_gpuCrashSessionClaimed.test_and_set())
	{
		throw Diagnostics::Error("GPU crash collection permits one session per process.");
	}

	// Callbacks and their DLL have no documented join barrier. Retain the anchor.
	m_session = new GpuCrashSession(api, launch);
	g_gpuCrashSession.store(m_session, std::memory_order_release);
}

RhiGpuCrash::~RhiGpuCrash()
{
	if (m_session != nullptr)
	{
		m_session->Shutdown();
	}
}

GpuCrashSession::GpuCrashSession(ERhiBackendApi api, const RhiGpuCrashLaunch& launch)
{
	if (api != ERhiBackendApi::D3D12 && api != ERhiBackendApi::Vulkan)
	{
		throw Diagnostics::Error("Aftermath requires the D3D12 or Vulkan backend.");
	}
	if (ExternalToolActivity::HasGraphicsCapture() || ExternalToolActivity::HasTrace())
	{
		throw Diagnostics::Error("Aftermath and injected capture/trace tools require separate launches.");
	}

	auto incidentId = Identifiers::CreateUuidV4String();
	std::copy(incidentId.begin(), incidentId.end(), m_incidentId.begin());

	if (!launch.ShaderExport.empty())
	{
		m_shaderPublication = std::make_unique<Files::FileSetReadScope>(Filesystem::GetCookedShaderRootPath());
	}
	auto identity = ResolveGpuCrashLaunchIdentity(api, launch.ShaderExport);

	m_aftermath.LoadStagedRuntime();

	const auto outputRoot = Filesystem::GetProductUserStatePaths().CrashesRoot / "GpuCrash";
	m_sink = std::make_unique<GpuCrashIncidentSink>(outputRoot, std::move(incidentId), std::move(identity));

	const AftermathCrashCallbacks callbacks{.Dump = DumpCallback, .ShaderDebug = DebugCallback, .Describe = DescriptionCallback, .ResolveMarker = MarkerCallback, .User = this};
	m_aftermath.Enable(api, callbacks);
}

GpuCrashSession::~GpuCrashSession() = default;

GpuCrashSession* GpuCrashSession::Current() noexcept
{
	return g_gpuCrashSession.load(std::memory_order_acquire);
}

bool GpuCrashSession::BeginLoss(std::int64_t nativeFailure) noexcept
{
	if (m_bLossClaimed.exchange(true))
	{
		return false;
	}

	m_lossDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	SinkBorrow borrow(*this);
	if (auto* sink = borrow.Get())
	{
		sink->BeginCollection(nativeFailure);
	}
	return true;
}

void GpuCrashSession::FinishLoss(std::int64_t nativeFailure) noexcept
{
	std::call_once(m_settleOnce, [this, nativeFailure] { Settle(true, nativeFailure); });
}

void GpuCrashSession::Shutdown() noexcept
{
	std::call_once(m_settleOnce, [this] { Settle(false, 0); });
}

void GpuCrashSession::Settle(bool bLoss, std::int64_t nativeFailure) noexcept
{
	const auto deadline = bLoss ? m_lossDeadline : std::chrono::steady_clock::now() + std::chrono::seconds(10);
	const bool bFinished = bLoss && m_aftermath.WaitForDump(deadline);

	if (!m_aftermath.Disable())
	{
		Incomplete();
	}

	// Reserve time to persist the terminal record even if the SDK used its full budget.
	const auto writerDeadline = bLoss ? deadline + std::chrono::seconds(2) : deadline;
	if (!CloseArtifactIntake(writerDeadline))
	{
		if (bLoss)
		{
			// The host preserves its original terminal native error.
			return;
		}
		Diagnostics::Fatal(LogGpuCrash, __FILE__, __LINE__, "GPU crash callbacks did not settle before the deadline; retaining sink storage until process exit.");
	}

	// No callback can borrow writer storage past this point. The anchor remains.
	auto* sink = m_sink.get();
	sink->Finalize(bFinished, std::chrono::steady_clock::now() >= deadline, nativeFailure);
	if (!sink->WaitUntilSettled(writerDeadline))
	{
		if (bLoss)
		{
			// The host preserves its original terminal native error.
			return;
		}
		Diagnostics::Fatal(LogGpuCrash, __FILE__, __LINE__, "GPU crash writer did not settle before the deadline; retaining its storage until process exit.");
	}

	std::lock_guard lock(m_sinkMutex);
	m_sink.reset();
	m_shaderPublication.reset();
}
