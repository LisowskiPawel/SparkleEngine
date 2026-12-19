#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Diagnostics/ExternalToolActivity.h"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <random>
#include <nlohmann/json.hpp>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrash, "RHI.GpuCrash");

static std::atomic<GpuCrashSession*> g_gpuCrashSession{nullptr};
static std::atomic_flag g_gpuCrashSessionClaimed;

static std::string CreateIncidentId()
{
	std::array<std::uint8_t, 16> bytes{};
	std::random_device random;
	for (std::uint8_t& byte : bytes)
	{
		byte = static_cast<std::uint8_t>(random());
	}
	bytes[6] = static_cast<std::uint8_t>((bytes[6] & 0x0fu) | 0x40u);
	bytes[8] = static_cast<std::uint8_t>((bytes[8] & 0x3fu) | 0x80u);

	std::string value;
	value.reserve(36);
	for (std::size_t index = 0; index < bytes.size(); ++index)
	{
		const bool bFirstSeparatorPair = index == 4 || index == 6;
		const bool bSecondSeparatorPair = index == 8 || index == 10;
		if (bFirstSeparatorPair || bSecondSeparatorPair)
		{
			value += '-';
		}
		std::format_to(std::back_inserter(value), "{:02x}", bytes[index]);
	}
	return value;
}

RhiGpuCrash::RhiGpuCrash(ERhiBackendApi api)
{
	if (g_gpuCrashSessionClaimed.test_and_set())
	{
		throw Diagnostics::Error("GPU crash collection permits one session per process.");
	}

	// Callbacks and their DLL have no documented join barrier. Retain the anchor.
	m_session = new GpuCrashSession(api);
	g_gpuCrashSession.store(m_session, std::memory_order_release);
}

RhiGpuCrash::~RhiGpuCrash()
{
	if (m_session != nullptr)
	{
		m_session->Shutdown();
	}
}

GpuCrashSession::GpuCrashSession(ERhiBackendApi api)
{
	if (api != ERhiBackendApi::D3D12 && api != ERhiBackendApi::Vulkan)
	{
		throw Diagnostics::Error("Aftermath requires the D3D12 or Vulkan backend.");
	}
	if (ExternalToolActivity::HasGraphicsCapture() || ExternalToolActivity::HasTrace())
	{
		throw Diagnostics::Error("Aftermath and injected capture/trace tools require separate launches.");
	}

	auto incidentId = CreateIncidentId();
	std::copy(incidentId.begin(), incidentId.end(), m_incidentId.begin());

	std::error_code symbolError;
	if (std::filesystem::is_directory(Filesystem::GetCookedShaderSymbolsRootPath(), symbolError))
	{
		try
		{
			m_shaderPublication = std::make_unique<Files::FileSetReadScope>(Filesystem::GetCookedShaderRootPath());
		}
		catch (const std::exception& failure)
		{
			SPDLOG_LOGGER_WARN(LogGpuCrash.GetLogger(), "Could not read shader publication for GPU crash symbols: {}", failure.what());
		}
	}

	auto identity = ResolveGpuCrashLaunchIdentity(api, m_shaderPublication != nullptr);
	if (!identity.contains("shaderExportPath"))
	{
		m_shaderPublication.reset();
	}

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
