// Reads the DRED breadcrumbs and page-fault allocations of a removed D3D12 device into log lines.

#include "D3D12/Diagnostics/D3D12DebugLayer.h"

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include "Core/Public/Strings/StringUtils.h"

  #include <algorithm>
  #include <format>

static std::string ReadDredName(const char* narrow, const wchar_t* wide)
{
	constexpr auto limit = 256;
	if (wide != nullptr && *wide != L'\0')
	{
		const auto length = wcsnlen(wide, limit);
		const std::wstring_view name(wide, length);
		return Strings::ToNarrow(name) + (length == limit ? " [truncated]" : "");
	}
	if (narrow != nullptr && *narrow != '\0')
	{
		const auto length = strnlen(narrow, limit);
		return std::string(narrow, length) + (length == limit ? " [truncated]" : "");
	}
	return "(unnamed)";
}

static std::string ReadBreadcrumbContext(const D3D12_AUTO_BREADCRUMB_NODE1& node, UINT completed)
{
	const UINT count = (std::min) (node.BreadcrumbContextsCount, 128u);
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

static void AppendBreadcrumbs(std::vector<std::string>& lines, const D3D12_AUTO_BREADCRUMB_NODE1* node)
{
	for (unsigned count = 0; node != nullptr && count < 16; ++count, node = node->pNext)
	{
		const UINT completed = node->pLastBreadcrumbValue ? *node->pLastBreadcrumbValue : 0u;
		const UINT historyIndex = (std::min) (completed, node->BreadcrumbCount);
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
		lines.push_back(std::move(message));
	}
	if (node != nullptr)
	{
		lines.push_back("DRED breadcrumb list truncated after 16 nodes.");
	}
}

static void AppendAllocations(std::vector<std::string>& lines, const D3D12_DRED_ALLOCATION_NODE1* node, std::string_view disposition)
{
	for (unsigned count = 0; node != nullptr && count < 8; ++count, node = node->pNext)
	{
		const auto name = ReadDredName(node->ObjectNameA, node->ObjectNameW);
		auto message = std::format("DRED {} allocation type={} (D3D12_DRED_ALLOCATION_TYPE) name='{}'", disposition, static_cast<unsigned>(node->AllocationType), name);
		lines.push_back(std::move(message));
	}
	if (node != nullptr)
	{
		const std::string text = std::format("DRED {} allocations truncated after 8 nodes.", disposition);
		lines.push_back(text);
	}
}

std::vector<std::string> D3D12DebugLayer::CollectCrashDiagnostics(ID3D12Device& device) const
{
	const HRESULT reason = device.GetDeviceRemovedReason();
	if (!m_bSupportsCrashDiagnostics || SUCCEEDED(reason))
	{
		return {};
	}

	std::vector<std::string> lines;
	const auto removedMessage = std::format("D3D12 device removed with HRESULT {:#010x}", static_cast<unsigned>(reason));
	lines.push_back(removedMessage);

	ComPtr<ID3D12DeviceRemovedExtendedData1> dred;
	const auto result = device.QueryInterface(IID_PPV_ARGS(dred.GetAddressOf()));
	if (FAILED(result))
	{
		lines.push_back("DRED breadcrumb and allocation data unavailable.");
		return lines;
	}

	D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 breadcrumbs{};
	const auto getAutoBreadcrumbsOutput1Result = dred->GetAutoBreadcrumbsOutput1(&breadcrumbs);
	if (SUCCEEDED(getAutoBreadcrumbsOutput1Result))
	{
		AppendBreadcrumbs(lines, breadcrumbs.pHeadAutoBreadcrumbNode);
	}

	D3D12_DRED_PAGE_FAULT_OUTPUT1 fault{};
	const auto getPageFaultAllocationOutput1Result = dred->GetPageFaultAllocationOutput1(&fault);
	const bool bFaultAvailable = SUCCEEDED(getPageFaultAllocationOutput1Result);
	if (bFaultAvailable && fault.PageFaultVA != 0)
	{
		const auto faultMessage = std::format("DRED page fault at GPU VA {:#018x}", fault.PageFaultVA);
		lines.push_back(faultMessage);
		AppendAllocations(lines, fault.pHeadExistingAllocationNode, "existing");
		AppendAllocations(lines, fault.pHeadRecentFreedAllocationNode, "recent-freed");
	}
	return lines;
}

#endif
