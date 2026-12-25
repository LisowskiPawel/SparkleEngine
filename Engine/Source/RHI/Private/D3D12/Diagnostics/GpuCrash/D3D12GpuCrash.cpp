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
try
{
	if (auto* session = GpuCrashSession::Current())
	{
		const auto& exports = GetAftermathExports(session->Aftermath());

		constexpr std::uint32_t flags = GFSDK_Aftermath_FeatureFlags_EnableMarkers | GFSDK_Aftermath_FeatureFlags_EnableResourceTracking | GFSDK_Aftermath_FeatureFlags_GenerateShaderDebugInfo
		    | GFSDK_Aftermath_FeatureFlags_EnableShaderErrorReporting;

		if (exports.Initialize(GFSDK_Aftermath_Version_API, flags, device) != GFSDK_Aftermath_Result_Success)
		{
			Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, "Aftermath rejected the selected D3D12 device/driver; requested launch cannot continue.");
		}
	}
}
catch (const std::exception& error)
{
	Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, error.what());
}

void D3D12GpuCrash::Resource(ID3D12Resource* resource) noexcept
{
	if (auto* session = GpuCrashSession::Current(); session != nullptr && resource != nullptr)
	{
		const auto update = GetAftermathExports(session->Aftermath()).UpdateResource;
		if (update(resource) != GFSDK_Aftermath_Result_Success)
		{
			session->Incomplete();
		}
	}
}

static void CollectDredReport(ID3D12Device* device, D3D12DebugLayer& diagnostics, GpuCrashSession& session) noexcept
{
	try
	{
		diagnostics.CollectCrashDiagnostics(device);

		std::string report;
		RhiDiagnosticMessage message;
		while (diagnostics.TryPopMessage(message))
		{
			report += message.Text + '\n';
		}
		session.Enqueue("dred.txt", std::as_bytes(std::span(report)));
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void D3D12GpuCrash::ObserveLoss(ID3D12Device* device, HRESULT result, D3D12DebugLayer* diagnostics) noexcept
{
	auto* session = GpuCrashSession::Current();
	const bool bActiveDevice = session != nullptr && device != nullptr;
	const bool bLossCandidate = bActiveDevice && FAILED(result);
	const bool bDeviceRemoved = bLossCandidate && FAILED(device->GetDeviceRemovedReason());
	if (!bDeviceRemoved || !session->BeginLoss())
	{
		return;
	}

	if (diagnostics != nullptr)
	{
		CollectDredReport(device, *diagnostics, *session);
	}
	else
	{
		session->Incomplete();
	}

	session->Finish(result);
}

void D3D12GpuCrash::ObserveLoss(ID3D12DeviceChild* source, HRESULT result, D3D12DebugLayer* diagnostics) noexcept
{
	if (FAILED(result) && GpuCrashSession::Current() != nullptr && source != nullptr)
	{
		Microsoft::WRL::ComPtr<ID3D12Device> device;
		if (SUCCEEDED(source->GetDevice(IID_PPV_ARGS(&device))))
		{
			ObserveLoss(device.Get(), result, diagnostics);
		}
	}
}

std::unique_ptr<D3D12GpuCrashContext> D3D12GpuCrashContext::CreateIfEnabled(ID3D12GraphicsCommandList* commands, RhiQueueType queue)
{
	if (auto* session = GpuCrashSession::Current())
	{
		return std::unique_ptr<D3D12GpuCrashContext>(new D3D12GpuCrashContext(*session, commands, queue));
	}
	return {};
}

D3D12GpuCrashContext::D3D12GpuCrashContext(GpuCrashSession& session, ID3D12GraphicsCommandList* commands, RhiQueueType queue) :
    m_session(session),
    m_contextId(D3D12GpuCrash::NextContext.fetch_add(1)),
    m_queue(queue)
{
	const auto& exports = D3D12GpuCrash::GetAftermathExports(session.Aftermath());
	if (exports.CreateContext(commands, &m_context) != GFSDK_Aftermath_Result_Success)
	{
		Diagnostics::Fatal(LogD3D12GpuCrash, __FILE__, __LINE__, "Aftermath command-list context creation failed.");
	}
}

D3D12GpuCrashContext::~D3D12GpuCrashContext()
{
	const auto& exports = D3D12GpuCrash::GetAftermathExports(m_session.Aftermath());
	if (m_context != nullptr && exports.ReleaseContext(m_context) != GFSDK_Aftermath_Result_Success)
	{
		m_session.Incomplete();
	}
}

void D3D12GpuCrashContext::Emit(const void* token) noexcept
{
	if (m_context != nullptr && token != nullptr)
	{
		try
		{
			const auto scope = m_session.Markers().Resolve(token);
			std::array<char, 128> text{};
			const auto written = std::format_to_n(text.data(), text.size() - 1, "q={} c={} r={} {}", static_cast<unsigned>(m_queue), m_contextId, m_recordingId, scope);
			if (written.size >= text.size())
			{
				m_session.Incomplete();
			}
			const auto size = std::min<std::size_t>(written.size, text.size() - 1);
			const auto& exports = D3D12GpuCrash::GetAftermathExports(m_session.Aftermath());
			if (exports.SetMarker(m_context, text.data(), static_cast<std::uint32_t>(size)) != GFSDK_Aftermath_Result_Success)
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
	Emit(m_scopes.Begin(label));
}

void D3D12GpuCrashContext::End() noexcept
{
	Emit(m_scopes.End());
}

void D3D12GpuCrashContext::Insert(std::string_view label) noexcept
{
	Emit(m_scopes.Insert(label));
}

void D3D12GpuCrashContext::Reset() noexcept
{
	++m_recordingId;
	m_scopes.Reset();
}
