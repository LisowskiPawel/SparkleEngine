#include "PCH.h"

#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <nlohmann/json.hpp>
#include <wrl/client.h>

static void CollectDredReport(ID3D12Device* device, D3D12DebugLayer& diagnostics, GpuCrashSession& session) noexcept
{
	try
	{
		diagnostics.CollectCrashDiagnostics(device);

		nlohmann::json report{{"resourceAliases", "ambiguous; native allocation candidates only"}, {"dred", nlohmann::json::array()}};
		RhiDiagnosticMessage message;
		while (diagnostics.TryPopMessage(message))
		{
			report["dred"].push_back(message.Text);
		}

		const auto text = report.dump();
		session.Enqueue({RhiGpuCrashArtifactKind::NativeDiagnostics, 0, 0}, std::as_bytes(std::span(text)));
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
	if (!bDeviceRemoved || !session->BeginLoss(result))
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

	session->FinishLoss(result);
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
