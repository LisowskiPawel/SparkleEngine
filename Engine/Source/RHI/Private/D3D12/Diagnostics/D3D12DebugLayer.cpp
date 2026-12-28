// Turns on the D3D12 and DXGI debug layers and crash data (DRED), and sends what they report to the engine log.

#include "D3D12/Diagnostics/D3D12DebugLayer.h"

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include "D3D12/Diagnostics/D3D12Result.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12DebugLayerLogger, "RHI.D3D12.DebugLayer");

static void LogUnavailable(std::string_view feature, HRESULT reason) noexcept
{
	SPDLOG_LOGGER_WARN(g_d3d12DebugLayerLogger, "{} unavailable: HRESULT 0x{:08X}.", feature, static_cast<std::uint32_t>(reason));
}

// The debug layer calls this on the thread that made the reported call.
static void __stdcall LogMessage(D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID id, LPCSTR description, void*) noexcept
{
	const bool bError = severity == D3D12_MESSAGE_SEVERITY_CORRUPTION || severity == D3D12_MESSAGE_SEVERITY_ERROR;
	const auto level = bError ? spdlog::level::err : spdlog::level::warn;
	SPDLOG_LOGGER_CALL(g_d3d12DebugLayerLogger, level, "{} [#{}]", description, static_cast<int>(id));
}

D3D12DebugLayer::D3D12DebugLayer(bool bEnableValidation, bool bEnableDred) noexcept
{
	if (bEnableDred)
	{
		EnableDred();
	}

	if (bEnableValidation)
	{
		ComPtr<ID3D12Debug> debug;
		const HRESULT result = D3D12GetDebugInterface(IID_PPV_ARGS(debug.GetAddressOf()));
		D3D12Result::RequireSuccess(result, "D3D12GetDebugInterface", g_d3d12DebugLayerLogger);
		debug->EnableDebugLayer();
	}
}

D3D12DebugLayer::~D3D12DebugLayer() noexcept
{
	if (m_bEnabledDXGILeakTracking)
	{
		m_dxgiDebug->DisableLeakTrackingForThread();
	}
}

void D3D12DebugLayer::StartMessageLog(ID3D12Device& device) noexcept
{
	HRESULT result = device.QueryInterface(IID_PPV_ARGS(m_infoQueue.ReleaseAndGetAddressOf()));
	const bool bResultSucceeded = SUCCEEDED(result);
	if (bResultSucceeded)
	{
		result = m_infoQueue->RegisterMessageCallback(&LogMessage, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &m_messageCallback);
	}

	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		LogUnavailable("D3D12 validation messages", result);
		return;
	}

	// The callback sees only what passes the storage filter.
	D3D12_MESSAGE_SEVERITY disabledSeverities[] = {D3D12_MESSAGE_SEVERITY_INFO, D3D12_MESSAGE_SEVERITY_MESSAGE};
	D3D12_MESSAGE_ID disabledMessages[] = {D3D12_MESSAGE_ID_FENCE_ZERO_WAIT};
	D3D12_INFO_QUEUE_FILTER filter{};
	filter.DenyList.NumSeverities = static_cast<UINT>(std::size(disabledSeverities));
	filter.DenyList.pSeverityList = disabledSeverities;
	filter.DenyList.NumIDs = static_cast<UINT>(std::size(disabledMessages));
	filter.DenyList.pIDList = disabledMessages;
	m_infoQueue->AddStorageFilterEntries(&filter);

	const BOOL bDebuggerAttached = IsDebuggerPresent();
	m_infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, bDebuggerAttached);
	m_infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, bDebuggerAttached);
	SPDLOG_LOGGER_INFO(g_d3d12DebugLayerLogger, "D3D12 validation is active; its warnings and errors go to this log.");
}

void D3D12DebugLayer::EnableDred() noexcept
{
	ComPtr<ID3D12DeviceRemovedExtendedDataSettings> settings;
	const HRESULT result = D3D12GetDebugInterface(IID_PPV_ARGS(settings.GetAddressOf()));
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		LogUnavailable("D3D12 crash diagnostics", result);
		return;
	}

	settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	settings->SetWatsonDumpEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> contextSettings;
	const auto asResult = settings.As(&contextSettings);
	const bool bAsResultSucceeded = SUCCEEDED(asResult);
	if (bAsResultSucceeded)
	{
		contextSettings->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	}

	m_bSupportsCrashDiagnostics = true;
}

void D3D12DebugLayer::InitDXGIDebug() noexcept
{
	const HRESULT result = DXGIGetDebugInterface1(0, IID_PPV_ARGS(m_dxgiDebug.GetAddressOf()));
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		LogUnavailable("DXGI live-object reporting", result);
		return;
	}

	const bool bIsLeakTrackingEnabledForThread = m_dxgiDebug->IsLeakTrackingEnabledForThread();
	if (!bIsLeakTrackingEnabledForThread)
	{
		m_dxgiDebug->EnableLeakTrackingForThread();
		m_bEnabledDXGILeakTracking = true;
	}
}

void D3D12DebugLayer::ReportLiveDeviceObjects(ID3D12Device& device) noexcept
{
	// The report below lists every live object as a message, which belongs in the debugger and not in the log. Dropping
	// the queue also removes the debug layer's own reference to the device from that list.
	const bool bHasInfoQueue = m_infoQueue != nullptr;
	if (bHasInfoQueue)
	{
		m_infoQueue->UnregisterMessageCallback(m_messageCallback);
		m_infoQueue.Reset();
	}

	ComPtr<ID3D12DebugDevice> debugDevice;
	HRESULT result = device.QueryInterface(IID_PPV_ARGS(debugDevice.GetAddressOf()));
	const bool bResultSucceeded = SUCCEEDED(result);
	if (bResultSucceeded)
	{
		OutputDebugStringW(L"D3D12 live device objects (detail + summary):\n");
		result = debugDevice->ReportLiveDeviceObjects(D3D12_RLDO_DETAIL | D3D12_RLDO_SUMMARY | D3D12_RLDO_IGNORE_INTERNAL);
	}

	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		LogUnavailable("D3D12 live-object report", result);
	}
}

void D3D12DebugLayer::ReportLiveDXGIObjects() noexcept
{
	const bool bMissingDxgiDebug = m_dxgiDebug == nullptr;
	if (bMissingDxgiDebug)
	{
		return;
	}

	OutputDebugStringW(L"DXGI live objects (detail + summary):\n");
	const HRESULT result = m_dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		LogUnavailable("DXGI live-object report", result);
	}
}

#endif
