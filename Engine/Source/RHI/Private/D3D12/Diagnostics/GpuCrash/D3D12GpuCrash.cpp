// Connects the D3D12 device and its command lists to Aftermath and reports DRED data after a device removal.
#include "PCH.h"
#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <exception>
#include <format>
#include <wrl/client.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogD3D12GpuCrash, "RHI.D3D12.GpuCrash");

namespace D3D12GpuCrash
{
	static std::atomic<std::uint64_t> NextContext{1};

	struct AftermathD3D12Exports final
	{
		PFN_GFSDK_Aftermath_DX12_Initialize Initialize;
		PFN_GFSDK_Aftermath_DX12_CreateContextHandle CreateContext;
		PFN_GFSDK_Aftermath_ReleaseContextHandle ReleaseContext;
		PFN_GFSDK_Aftermath_SetEventMarker SetMarker;
		PFN_GFSDK_Aftermath_DX12_UpdateResourceInfo UpdateResource;
	};

	static const AftermathD3D12Exports& GetAftermathExports(const AftermathCrashDumps& aftermath)
	{
		static const AftermathD3D12Exports exports{
			reinterpret_cast<PFN_GFSDK_Aftermath_DX12_Initialize>(aftermath.RequireExport("GFSDK_Aftermath_DX12_Initialize")),
			reinterpret_cast<PFN_GFSDK_Aftermath_DX12_CreateContextHandle>(aftermath.RequireExport("GFSDK_Aftermath_DX12_CreateContextHandle")),
			reinterpret_cast<PFN_GFSDK_Aftermath_ReleaseContextHandle>(aftermath.RequireExport("GFSDK_Aftermath_ReleaseContextHandle")),
			reinterpret_cast<PFN_GFSDK_Aftermath_SetEventMarker>(aftermath.RequireExport("GFSDK_Aftermath_SetEventMarker")),
			reinterpret_cast<PFN_GFSDK_Aftermath_DX12_UpdateResourceInfo>(aftermath.RequireExport("GFSDK_Aftermath_DX12_UpdateResourceInfo"))};
		return exports;
	}
}

void D3D12GpuCrash::Initialize(ID3D12Device* device)
{
	auto* const session = GpuCrashSession::Current();
	const bool bMissingSession = session == nullptr;
	if (bMissingSession)
	{
		return;
	}

	try
	{
		const auto& aftermath = session->Aftermath();
		const auto& exports = GetAftermathExports(aftermath);
		constexpr std::uint32_t flags = GFSDK_Aftermath_FeatureFlags_EnableMarkers | GFSDK_Aftermath_FeatureFlags_EnableResourceTracking | GFSDK_Aftermath_FeatureFlags_GenerateShaderDebugInfo
			| GFSDK_Aftermath_FeatureFlags_EnableShaderErrorReporting;
		const bool bInitializeDiffers = exports.Initialize(GFSDK_Aftermath_Version_API, flags, device) != GFSDK_Aftermath_Result_Success;
		if (bInitializeDiffers)
		{
			Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, "Aftermath rejected the selected D3D12 device/driver; requested launch cannot continue.");
		}
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, reason);
	}
}

void D3D12GpuCrash::Resource(ID3D12Resource* resource) noexcept
{
	{
		auto* session = GpuCrashSession::Current();
		const bool bCanTrackResource = session != nullptr && resource != nullptr;
		if (bCanTrackResource)
		{
			const auto& aftermath = session->Aftermath();
			const auto update = GetAftermathExports(aftermath).UpdateResource;
			const bool bUpdateDiffers = update(resource) != GFSDK_Aftermath_Result_Success;
			if (bUpdateDiffers)
			{
				session->Incomplete();
			}
		}
	}
}

static void CollectDredReport(ID3D12Device& device, const D3D12DebugLayer& diagnostics, GpuCrashSession& session) noexcept
{
	try
	{
		std::string report;
		for (const std::string& line : diagnostics.CollectCrashDiagnostics(device))
		{
			report += line + '\n';
		}

		session.Enqueue("dred.txt", std::as_bytes(std::span(report)));
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void D3D12GpuCrash::ObserveLoss(ID3D12Device* device, HRESULT result, const D3D12DebugLayer* diagnostics) noexcept
{
	auto* session = GpuCrashSession::Current();
	const bool bActiveDevice = session != nullptr && device != nullptr;
	const bool bLossCandidate = bActiveDevice && FAILED(result);
	if (!bLossCandidate)
	{
		return;
	}

	const HRESULT removalReason = device->GetDeviceRemovedReason();
	const bool bDeviceRemoved = FAILED(removalReason);
	const bool bSkipLoss = !bDeviceRemoved || !session->BeginLoss();
	if (bSkipLoss)
	{
		return;
	}

	const bool bHasDiagnostics = diagnostics != nullptr;
	if (bHasDiagnostics)
	{
		CollectDredReport(*device, *diagnostics, *session);
	}
	else
	{
		session->Incomplete();
	}

	session->Finish(result);
}

std::unique_ptr<D3D12GpuCrashContext> D3D12GpuCrashContext::CreateIfEnabled(ID3D12GraphicsCommandList* commands, RhiQueueType queue)
{
	{
		auto* session = GpuCrashSession::Current();
		const bool bHasSession = static_cast<bool>(session);
		if (bHasSession)
		{
			auto ifEnabled = std::unique_ptr<D3D12GpuCrashContext>(new D3D12GpuCrashContext(*session, commands, queue));
			return ifEnabled;
		}
	}

	return {};
}

D3D12GpuCrashContext::D3D12GpuCrashContext(GpuCrashSession& session, ID3D12GraphicsCommandList* commands, RhiQueueType queue) :
	m_session(session),
	m_contextId(D3D12GpuCrash::NextContext.fetch_add(1)),
	m_queue(queue)
{
	const auto& aftermath = session.Aftermath();
	const auto& exports = D3D12GpuCrash::GetAftermathExports(aftermath);
	const bool bCreateContextDiffers = exports.CreateContext(commands, &m_context) != GFSDK_Aftermath_Result_Success;
	if (bCreateContextDiffers)
	{
		Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, "Aftermath command-list context creation failed.");
	}
}

D3D12GpuCrashContext::~D3D12GpuCrashContext()
{
	const auto& aftermath = m_session.Aftermath();
	const auto& exports = D3D12GpuCrash::GetAftermathExports(aftermath);
	const bool bReleaseFailed = m_context != nullptr && exports.ReleaseContext(m_context) != GFSDK_Aftermath_Result_Success;
	if (bReleaseFailed)
	{
		m_session.Incomplete();
	}
}

void D3D12GpuCrashContext::Emit(const void* token) noexcept
{
	const bool bCanSetMarker = m_context != nullptr && token != nullptr;
	if (bCanSetMarker)
	{
		try
		{
			const auto scope = m_session.Markers().Resolve(token);
			std::array<char, 128> text{};
			auto* const textData = text.data();
			const auto written = std::format_to_n(textData, text.size() - 1, "q={} c={} r={} {}", static_cast<unsigned>(m_queue), m_contextId, m_recordingId, scope);
			const bool bWrittenSizeAtOrAboveLimit = written.size >= text.size();
			if (bWrittenSizeAtOrAboveLimit)
			{
				m_session.Incomplete();
			}

			const auto size = std::min<std::size_t>(written.size, text.size() - 1);
			const auto& aftermath = m_session.Aftermath();
			const auto& exports = D3D12GpuCrash::GetAftermathExports(aftermath);
			const bool bSetMarkerDiffers = exports.SetMarker(m_context, text.data(), static_cast<std::uint32_t>(size)) != GFSDK_Aftermath_Result_Success;
			if (bSetMarkerDiffers)
			{
				m_session.Incomplete();
			}
		}
		catch (...)
		{
			m_session.Incomplete();
		}
	}
}

void D3D12GpuCrashContext::Begin(std::string_view label) noexcept
{
	const auto marker = m_scopes.Begin(label);
	Emit(marker);
}

void D3D12GpuCrashContext::End() noexcept
{
	const auto marker = m_scopes.End();
	Emit(marker);
}

void D3D12GpuCrashContext::Insert(std::string_view label) noexcept
{
	const auto marker = m_scopes.Insert(label);
	Emit(marker);
}

void D3D12GpuCrashContext::Reset() noexcept
{
	++m_recordingId;
	m_scopes.Reset();
}
