#include "PCH.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING

#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <cstring>
#include <format>

static std::string ReadDredName(const char* narrow, const wchar_t* wide)
{
	constexpr auto limit = 256;
	if (wide != nullptr && *wide != L'\0')
	{
		const auto length = wcsnlen(wide, limit);
		return Strings::ToNarrow(std::wstring_view(wide, length)) + (length == limit ? " [truncated]" : "");
	}
	if (narrow != nullptr && *narrow != '\0')
	{
		const auto length = strnlen(narrow, limit);
		return std::string(narrow, length) + (length == limit ? " [truncated]" : "");
	}
	return "(unnamed)";
}

static void AppendDredMessage(std::deque<RhiDiagnosticMessage>& messages, ERhiDiagnosticMessageSeverity severity, std::string text)
{
	messages.push_back({.Severity = severity, .Category = ERhiDiagnosticMessageCategory::Driver, .Text = std::move(text)});
}

static std::string ReadBreadcrumbContext(const D3D12_AUTO_BREADCRUMB_NODE1& node, UINT completed)
{
	const UINT count = (std::min)(node.BreadcrumbContextsCount, 128u);
	if (node.pBreadcrumbContexts != nullptr)
	{
		for (UINT index = count; index > 0; --index)
		{
			const auto& context = node.pBreadcrumbContexts[index - 1];
			if (context.BreadcrumbIndex <= completed && context.pContextString != nullptr)
			{
				return ReadDredName(nullptr, context.pContextString) + (count < node.BreadcrumbContextsCount ? " [contexts truncated]" : "");
			}
		}
	}
	return count < node.BreadcrumbContextsCount ? "(unavailable; contexts truncated)" : "(unavailable)";
}

static void AppendBreadcrumbs(std::deque<RhiDiagnosticMessage>& messages, const D3D12_AUTO_BREADCRUMB_NODE1* node)
{
	for (unsigned count = 0; node != nullptr && count < 16; ++count, node = node->pNext)
	{
		const UINT completed = node->pLastBreadcrumbValue ? *node->pLastBreadcrumbValue : 0u;
		const UINT historyIndex = (std::min)(completed, node->BreadcrumbCount);
		const bool bHasLastOperation = node->pCommandHistory != nullptr && historyIndex != 0;
		const auto operation = bHasLastOperation ? std::to_string(static_cast<unsigned>(node->pCommandHistory[historyIndex - 1])) : "unavailable";
		const auto list = ReadDredName(node->pCommandListDebugNameA, node->pCommandListDebugNameW);
		const auto queue = ReadDredName(node->pCommandQueueDebugNameA, node->pCommandQueueDebugNameW);
		const auto context = ReadBreadcrumbContext(*node, completed);

		auto message = std::format(
			"DRED queue='{}' commandList='{}' completed={}/{} lastOp={} (D3D12_AUTO_BREADCRUMB_OP) context='{}'",
			queue,
			list,
			completed,
			node->BreadcrumbCount,
			operation,
			context);
		AppendDredMessage(messages, ERhiDiagnosticMessageSeverity::Error, std::move(message));
	}
	if (node != nullptr)
	{
		AppendDredMessage(messages, ERhiDiagnosticMessageSeverity::Warning, "DRED breadcrumb list truncated after 16 nodes.");
	}
}

static void AppendAllocations(std::deque<RhiDiagnosticMessage>& messages, const D3D12_DRED_ALLOCATION_NODE1* node, std::string_view disposition)
{
	for (unsigned count = 0; node != nullptr && count < 8; ++count, node = node->pNext)
	{
		const auto name = ReadDredName(node->ObjectNameA, node->ObjectNameW);
		auto message = std::format("DRED {} allocation type={} (D3D12_DRED_ALLOCATION_TYPE) name='{}'", disposition, static_cast<unsigned>(node->AllocationType), name);
		AppendDredMessage(messages, ERhiDiagnosticMessageSeverity::Error, std::move(message));
	}
	if (node != nullptr)
	{
		AppendDredMessage(messages, ERhiDiagnosticMessageSeverity::Warning, std::format("DRED {} allocations truncated after 8 nodes.", disposition));
	}
}

void D3D12DebugLayer::CollectCrashDiagnostics(ID3D12Device* device)
{
	if (device == nullptr || !m_bSupportsCrashDiagnostics)
	{
		return;
	}
	const HRESULT reason = device->GetDeviceRemovedReason();
	if (SUCCEEDED(reason))
	{
		return;
	}

	DrainStoredMessages();
	AppendDredMessage(m_messages, ERhiDiagnosticMessageSeverity::Fatal, std::format("D3D12 device removed with HRESULT {:#010x}", static_cast<unsigned>(reason)));

	ComPtr<ID3D12DeviceRemovedExtendedData1> dred;
	if (FAILED(device->QueryInterface(IID_PPV_ARGS(dred.GetAddressOf()))))
	{
		AppendDredMessage(m_messages, ERhiDiagnosticMessageSeverity::Warning, "DRED breadcrumb and allocation data unavailable.");
		return;
	}

	D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 breadcrumbs{};
	if (SUCCEEDED(dred->GetAutoBreadcrumbsOutput1(&breadcrumbs)))
	{
		AppendBreadcrumbs(m_messages, breadcrumbs.pHeadAutoBreadcrumbNode);
	}

	D3D12_DRED_PAGE_FAULT_OUTPUT1 fault{};
	const bool bFaultAvailable = SUCCEEDED(dred->GetPageFaultAllocationOutput1(&fault));
	if (bFaultAvailable && fault.PageFaultVA != 0)
	{
		AppendDredMessage(m_messages, ERhiDiagnosticMessageSeverity::Fatal, std::format("DRED page fault at GPU VA {:#018x}", fault.PageFaultVA));
		AppendAllocations(m_messages, fault.pHeadExistingAllocationNode, "existing");
		AppendAllocations(m_messages, fault.pHeadRecentFreedAllocationNode, "recent-freed");
	}
}

#endif
