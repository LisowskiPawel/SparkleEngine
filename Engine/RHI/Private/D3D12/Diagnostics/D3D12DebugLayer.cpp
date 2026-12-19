#include "PCH.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include "Core/Public/Formatting/HexFormat.h"

  #include <algorithm>
  #include <cstring>
  #include <optional>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12DiagnosticsLogger, "RHI.D3D12.Diagnostics");

namespace D3D12DebugLayerDiagnostics
{
	constexpr UINT64 MaximumStoredMessages = 256;
	constexpr SIZE_T MaximumMessageBytes = 64u * 1024u;

	std::string FormatHRESULT(HRESULT hr)
	{
		return Formatting::FormatPrefixedHexUInt32(static_cast<std::uint32_t>(hr));
	}

	ERhiDiagnosticMessageSeverity ToDiagnosticSeverity(D3D12_MESSAGE_SEVERITY severity) noexcept
	{
		switch (severity)
		{
			case D3D12_MESSAGE_SEVERITY_CORRUPTION:
				return ERhiDiagnosticMessageSeverity::Fatal;
			case D3D12_MESSAGE_SEVERITY_ERROR:
				return ERhiDiagnosticMessageSeverity::Error;
			case D3D12_MESSAGE_SEVERITY_WARNING:
				return ERhiDiagnosticMessageSeverity::Warning;
			case D3D12_MESSAGE_SEVERITY_INFO:
				return ERhiDiagnosticMessageSeverity::Info;
			case D3D12_MESSAGE_SEVERITY_MESSAGE:
			default:
				return ERhiDiagnosticMessageSeverity::Verbose;
		}
	}

	ERhiDiagnosticMessageCategory ToDiagnosticCategory(D3D12_MESSAGE_CATEGORY category) noexcept
	{
		switch (category)
		{
			case D3D12_MESSAGE_CATEGORY_COMPILATION:
			case D3D12_MESSAGE_CATEGORY_SHADER:
				return ERhiDiagnosticMessageCategory::Shader;
			case D3D12_MESSAGE_CATEGORY_RESOURCE_MANIPULATION:
				return ERhiDiagnosticMessageCategory::ResourceLifetime;
			case D3D12_MESSAGE_CATEGORY_STATE_CREATION:
			case D3D12_MESSAGE_CATEGORY_STATE_SETTING:
			case D3D12_MESSAGE_CATEGORY_STATE_GETTING:
			case D3D12_MESSAGE_CATEGORY_EXECUTION:
				return ERhiDiagnosticMessageCategory::Validation;
			case D3D12_MESSAGE_CATEGORY_APPLICATION_DEFINED:
			case D3D12_MESSAGE_CATEGORY_MISCELLANEOUS:
			case D3D12_MESSAGE_CATEGORY_INITIALIZATION:
			case D3D12_MESSAGE_CATEGORY_CLEANUP:
			default:
				return ERhiDiagnosticMessageCategory::General;
		}
	}

	void FilterValidationMessages(ID3D12InfoQueue& queue) noexcept
	{
		D3D12_MESSAGE_SEVERITY disabledSeverities[] = {D3D12_MESSAGE_SEVERITY_INFO, D3D12_MESSAGE_SEVERITY_MESSAGE};
		D3D12_MESSAGE_ID disabledMessages[] = {D3D12_MESSAGE_ID_FENCE_ZERO_WAIT};
		D3D12_INFO_QUEUE_FILTER filter = {};
		filter.DenyList.NumSeverities = static_cast<UINT>(std::size(disabledSeverities));
		filter.DenyList.pSeverityList = disabledSeverities;
		filter.DenyList.NumIDs = static_cast<UINT>(std::size(disabledMessages));
		filter.DenyList.pIDList = disabledMessages;
		queue.AddStorageFilterEntries(&filter);
	}

	std::optional<RhiDiagnosticMessage> ReadStoredMessage(ID3D12InfoQueue& queue, UINT64 index, SIZE_T length)
	{
		std::vector<char> messageData(length);
		auto* message = reinterpret_cast<D3D12_MESSAGE*>(messageData.data());
		if (FAILED(queue.GetMessage(index, message, &length)))
		{
			return std::nullopt;
		}

		const char* const description = message->pDescription;
		const std::size_t descriptionLength = description != nullptr ? strnlen(description, length) : 0;
		std::string text = description != nullptr ? std::string(description, descriptionLength) : "";

		return RhiDiagnosticMessage{.Severity = ToDiagnosticSeverity(message->Severity), .Category = ToDiagnosticCategory(message->Category), .Text = std::move(text)};
	}
}

using namespace D3D12DebugLayerDiagnostics;

D3D12DebugLayer::D3D12DebugLayer(bool bEnableValidation, bool bEnableDred)
{
	if (bEnableDred)
	{
		InitDredSettings();
	}
	if (bEnableValidation)
	{
		InitD3D12Debug();
	}
}

D3D12DebugLayer::~D3D12DebugLayer() noexcept
{
  #if ENGINE_GPU_VALIDATION
	if (m_bEnabledDXGILeakTracking)
	{
		m_dxgiDebug->DisableLeakTrackingForThread();
	}
  #endif
	m_messages.clear();
	m_infoQueue.Reset();
	m_d3d12Debug.Reset();
}

void D3D12DebugLayer::InitializeInfoQueue(ID3D12Device& device)
{
	const HRESULT infoQueueHr = device.QueryInterface(IID_PPV_ARGS(m_infoQueue.ReleaseAndGetAddressOf()));
	if (FAILED(infoQueueHr))
	{
		m_infoQueue.Reset();
		m_messages.clear();
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "D3D12 debug messages unavailable: ID3D12InfoQueue query failed with HRESULT {}.", FormatHRESULT(infoQueueHr));
		return;
	}

	const BOOL debuggerAttached = IsDebuggerPresent();
	m_infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, debuggerAttached);
	m_infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, debuggerAttached);

	FilterValidationMessages(*m_infoQueue.Get());
	ClearMessages();
}

bool D3D12DebugLayer::SupportsDebugMessages() const noexcept
{
	return m_infoQueue != nullptr;
}

bool D3D12DebugLayer::TryPopMessage(RhiDiagnosticMessage& outMessage)
{
	if (!SupportsDebugMessages() && m_messages.empty())
	{
		return false;
	}

	if (m_messages.empty())
	{
		DrainStoredMessages();
	}

	if (m_messages.empty())
	{
		return false;
	}

	outMessage = std::move(m_messages.front());
	m_messages.pop_front();
	return true;
}

void D3D12DebugLayer::ClearMessages() noexcept
{
	m_messages.clear();
	if (m_infoQueue != nullptr)
	{
		m_infoQueue->ClearStoredMessages();
	}
}

bool D3D12DebugLayer::SupportsCrashDiagnostics() const noexcept
{
	return m_bSupportsCrashDiagnostics;
}

void D3D12DebugLayer::InitDredSettings() noexcept
{
	ComPtr<ID3D12DeviceRemovedExtendedDataSettings> dredSettings;
	const HRESULT dredHr = D3D12GetDebugInterface(IID_PPV_ARGS(dredSettings.ReleaseAndGetAddressOf()));
	if (FAILED(dredHr))
	{
		m_bSupportsCrashDiagnostics = false;
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "D3D12 crash diagnostics unavailable: DRED settings interface query failed with HRESULT {}.", FormatHRESULT(dredHr));
		return;
	}

	dredSettings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	dredSettings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	dredSettings->SetWatsonDumpEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);

	ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> dredSettings1;
	if (SUCCEEDED(dredSettings->QueryInterface(IID_PPV_ARGS(dredSettings1.ReleaseAndGetAddressOf()))))
	{
		dredSettings1->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
	}

	m_bSupportsCrashDiagnostics = true;
}

void D3D12DebugLayer::InitD3D12Debug()
{
	CHECK_D3D12(D3D12GetDebugInterface(IID_PPV_ARGS(m_d3d12Debug.ReleaseAndGetAddressOf())));
	m_d3d12Debug->EnableDebugLayer();
}

  #if ENGINE_GPU_VALIDATION
void D3D12DebugLayer::InitDXGIDebug() noexcept
{
	const HRESULT result = DXGIGetDebugInterface1(0, IID_PPV_ARGS(m_dxgiDebug.GetAddressOf()));
	if (FAILED(result))
	{
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "DXGI live-object reporting unavailable: IDXGIDebug1 query failed with HRESULT {}.", FormatHRESULT(result));
		return;
	}

	if (!m_dxgiDebug->IsLeakTrackingEnabledForThread())
	{
		m_dxgiDebug->EnableLeakTrackingForThread();
		m_bEnabledDXGILeakTracking = true;
	}
}

void D3D12DebugLayer::ReportLiveDeviceObjects(ID3D12Device& device) noexcept
{
	// Drop the debug layer's own device reference before taking the snapshot.
	m_infoQueue.Reset();

	ComPtr<ID3D12DebugDevice2> detailedDebugDevice;
	ComPtr<ID3D12DebugDevice> debugDevice;
	HRESULT queryResult = device.QueryInterface(IID_PPV_ARGS(detailedDebugDevice.GetAddressOf()));
	if (SUCCEEDED(queryResult))
	{
		debugDevice = std::move(detailedDebugDevice);
	}
	else
	{
		queryResult = device.QueryInterface(IID_PPV_ARGS(debugDevice.GetAddressOf()));
	}
	if (FAILED(queryResult))
	{
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "D3D12 live-object reporting unavailable: ID3D12DebugDevice query failed with HRESULT {}.", FormatHRESULT(queryResult));
		return;
	}

	OutputDebugStringW(L"D3D12 live device objects (detail + summary):\n");
	const HRESULT reportResult = debugDevice->ReportLiveDeviceObjects(D3D12_RLDO_DETAIL | D3D12_RLDO_SUMMARY | D3D12_RLDO_IGNORE_INTERNAL);
	if (FAILED(reportResult))
	{
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "D3D12 live-object report failed with HRESULT {}.", FormatHRESULT(reportResult));
	}
}

void D3D12DebugLayer::ReportLiveDXGIObjects() noexcept
{
	if (m_dxgiDebug == nullptr)
	{
		return;
	}

	OutputDebugStringW(L"DXGI live objects (detail + summary):\n");
	const HRESULT result = m_dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
	if (FAILED(result))
	{
		SPDLOG_LOGGER_WARN(g_d3d12DiagnosticsLogger, "DXGI live-object report failed with HRESULT {}.", FormatHRESULT(result));
	}
}
  #endif

void D3D12DebugLayer::DrainStoredMessages()
{
	if (m_infoQueue == nullptr)
	{
		return;
	}

	const UINT64 numMessages = m_infoQueue->GetNumStoredMessagesAllowedByRetrievalFilter();
	const UINT64 messagesToRead = (std::min) (numMessages, MaximumStoredMessages);
	bool bTruncated = numMessages > messagesToRead;
	for (UINT64 messageIndex = 0; messageIndex < messagesToRead; ++messageIndex)
	{
		SIZE_T messageLength = 0;
		if (FAILED(m_infoQueue->GetMessage(messageIndex, nullptr, &messageLength)) || messageLength == 0)
		{
			continue;
		}
		if (messageLength > MaximumMessageBytes)
		{
			bTruncated = true;
			continue;
		}

		if (auto message = ReadStoredMessage(*m_infoQueue.Get(), messageIndex, messageLength))
		{
			m_messages.push_back(std::move(*message));
		}
	}
	if (bTruncated)
	{
		m_messages.push_back(
		    RhiDiagnosticMessage{
		        .Severity = ERhiDiagnosticMessageSeverity::Warning,
		        .Category = ERhiDiagnosticMessageCategory::Driver,
		        .Text = "D3D12 validation messages truncated to 256 entries of at most 64 KiB."});
	}

	m_infoQueue->ClearStoredMessages();
}

#endif
