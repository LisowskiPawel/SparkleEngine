#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Diagnostics/VulkanRenderDiagnostics.h"

#include "Commands/RenderCommandList.h"
#include "Diagnostics/RhiDiagnosticsComposition.h"
#include "Interop/RhiInteropService.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Diagnostics/VulkanDebugNames.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include "Core/Public/Strings/StringUtils.h"

#include <memory>
#include <string>
#include <utility>

class VulkanRenderObjectDiagnostics final : public RenderObjectDiagnostics
{
public:
	explicit VulkanRenderObjectDiagnostics(VulkanRhi& rhi) noexcept :
		m_rhi(rhi)
	{
	}

	void SetDebugName(const RenderCommandList& commandList, std::wstring_view debugName) noexcept override
	{
		SetDebugName(
			VK_OBJECT_TYPE_COMMAND_BUFFER,
			reinterpret_cast<std::uint64_t>(
				commandList.GetNativeHandle(RhiNativeInteropRequest{.Consumer = ERhiNativeInteropConsumer::Diagnostics, .Reason = "Assign Vulkan command buffer debug name"}).Value),
			debugName);
	}

	void SetDebugName(RhiResourceHandle resource, std::wstring_view debugName) noexcept override { SetDebugName(VK_OBJECT_TYPE_UNKNOWN, reinterpret_cast<std::uint64_t>(resource.Value), debugName); }

	void SetDebugName(RhiOwnedMemoryBlockHandle memoryBlock, std::wstring_view debugName) noexcept override
	{
		VulkanGpuMemoryBlockRecord* const record = GetVulkanGpuMemoryBlockRecord(memoryBlock);
		if (record != nullptr)
		{
			SetVulkanMemoryBlockRecordDebugName(*record, debugName);
		}
	}

	void SetDebugName(RhiOwnedResourceHandle resource, std::wstring_view debugName) noexcept override
	{
		VulkanGpuAllocationRecord* const record = GetVulkanGpuAllocationRecord(resource);
		if (record != nullptr)
		{
			SetVulkanAllocationRecordDebugName(*record, debugName);
		}
	}

private:
	void SetDebugName(VkObjectType objectType, std::uint64_t objectHandle, std::wstring_view debugName) noexcept
	{
		if (objectHandle == 0 || debugName.empty())
		{
			return;
		}

		const std::string narrowName = Strings::ToNarrow(debugName);
		(void) VulkanDebugNames::SetObjectName(m_rhi.GetSetDebugUtilsObjectName(), m_rhi.GetDevice(), objectType, objectHandle, narrowName);
	}

	VulkanRhi& m_rhi;
};

std::unique_ptr<RenderDiagnostics> CreateVulkanRenderDiagnostics(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator)
{
	auto objectDiagnostics = std::make_unique<VulkanRenderObjectDiagnostics>(rhi);

	return CreateRhiDiagnosticsComposition(std::move(objectDiagnostics), rhi.GetMessageDiagnostics(), memoryAllocator);
}
