#include "PCH.h"

#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <wrl/client.h>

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
