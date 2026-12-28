// Turns on the D3D12 and DXGI debug layers and crash data (DRED), and sends what they report to the engine log.

#pragma once

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include <d3d12.h>
  #include <d3d12sdklayers.h>
  #include <dxgidebug.h>
  #include <wrl/client.h>

  #include <string>
  #include <vector>

using Microsoft::WRL::ComPtr;

class D3D12DebugLayer final
{
public:
	// Both layers must be on before the device is created.
	D3D12DebugLayer(bool bEnableValidation, bool bEnableDred) noexcept;
	~D3D12DebugLayer() noexcept;

	D3D12DebugLayer(const D3D12DebugLayer&) = delete;
	D3D12DebugLayer& operator=(const D3D12DebugLayer&) = delete;
	D3D12DebugLayer(D3D12DebugLayer&&) = delete;
	D3D12DebugLayer& operator=(D3D12DebugLayer&&) = delete;

	void StartMessageLog(ID3D12Device& device) noexcept;

	bool SupportsCrashDiagnostics() const noexcept { return m_bSupportsCrashDiagnostics; }

	// The removal reason and the DRED data of a removed device; empty while the device is alive.
	std::vector<std::string> CollectCrashDiagnostics(ID3D12Device& device) const;

	void InitDXGIDebug() noexcept;
	void ReportLiveDeviceObjects(ID3D12Device& device) noexcept;
	void ReportLiveDXGIObjects() noexcept;

private:
	void EnableDred() noexcept;

	ComPtr<IDXGIDebug1> m_dxgiDebug;
	ComPtr<ID3D12InfoQueue1> m_infoQueue;
	DWORD m_messageCallback = 0;
	bool m_bEnabledDXGILeakTracking = false;
	bool m_bSupportsCrashDiagnostics = false;
};

#endif
