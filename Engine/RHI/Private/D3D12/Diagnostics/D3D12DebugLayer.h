#pragma once
#include "RHI/Public/Diagnostics/RhiDiagnostics.h"

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Device/RenderHardwareInterface.h"

  #include <deque>
  #include <wrl/client.h>
  #include <d3d12.h>

  #if ENGINE_GPU_VALIDATION
	#include <dxgidebug.h>
  #endif

using Microsoft::WRL::ComPtr;

class D3D12DebugLayer final
{
public:
	explicit D3D12DebugLayer(bool bEnableValidation = true);

	~D3D12DebugLayer() noexcept;

	D3D12DebugLayer(const D3D12DebugLayer&) = delete;
	D3D12DebugLayer& operator=(const D3D12DebugLayer&) = delete;
	D3D12DebugLayer(D3D12DebugLayer&&) = delete;
	D3D12DebugLayer& operator=(D3D12DebugLayer&&) = delete;

	void InitializeInfoQueue(ID3D12Device& device);
	bool SupportsDebugMessages() const noexcept;
	bool TryPopMessage(RhiDiagnosticMessage& outMessage);
	void ClearMessages() noexcept;
	bool SupportsCrashDiagnostics() const noexcept;
	void CollectCrashDiagnostics(ID3D12Device* device);

  #if ENGINE_GPU_VALIDATION
	void InitDXGIDebug() noexcept;
	void ReportLiveDeviceObjects(ID3D12Device& device) noexcept;
	void ReportLiveDXGIObjects() noexcept;
  #endif

private:
	void DrainStoredMessages();
	void InitDredSettings() noexcept;
	void InitD3D12Debug();

	ComPtr<ID3D12Debug> m_d3d12Debug;
  #if ENGINE_GPU_VALIDATION
	ComPtr<IDXGIDebug1> m_dxgiDebug;
	bool m_bEnabledDXGILeakTracking = false;
  #endif
	ComPtr<ID3D12InfoQueue> m_infoQueue;
	std::deque<RhiDiagnosticMessage> m_messages;
	bool m_bSupportsCrashDiagnostics = false;
};

#endif
