#include "Vulkan/VulkanPCH.h"

#include "Vulkan/RayTracing/VulkanRayTracingShaderTable.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RayTracing/RhiRayTracingShaderTablePacking.h"
#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"

#include <limits>
#include <vector>

static std::vector<std::byte> QueryShaderGroupHandles(VulkanRhi& rhi, const VulkanRayTracingPipeline& pipeline, const RhiRayTracingCapabilities& capabilities)
{
	const std::uint64_t handleBytes = static_cast<std::uint64_t>(pipeline.GetShaderGroupCount()) * capabilities.ShaderGroupHandleSizeInBytes;
	if (handleBytes == 0 || handleBytes > std::numeric_limits<std::size_t>::max())
	{
		throw Diagnostics::Error("Vulkan shader-group handle size is invalid.");
	}
	std::vector<std::byte> groupHandles(static_cast<std::size_t>(handleBytes));
	const VkResult handleResult = rhi.GetRayTracingShaderGroupHandles()(rhi.GetDevice(), pipeline.GetPipeline(), 0, pipeline.GetShaderGroupCount(), groupHandles.size(), groupHandles.data());
	if (!VulkanResult::Succeeded(handleResult))
	{
		throw Diagnostics::Error(VulkanResult::FormatFailure("vkGetRayTracingShaderGroupHandlesKHR", handleResult));
	}

	return groupHandles;
}

static std::unique_ptr<VulkanGpuAllocationRecord> UploadShaderTable(
	VulkanGpuMemoryAllocator& memoryAllocator,
	std::span<const std::byte> bytes,
	const RhiRayTracingCapabilities& capabilities,
	const wchar_t* debugName)
{
	const VkBufferCreateInfo bufferInfo{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.size = bytes.size(),
		.usage = VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = 0,
		.pQueueFamilyIndices = nullptr
	};

	std::unique_ptr<VulkanGpuAllocationRecord> allocation = memoryAllocator.CreateBuffer(
		bufferInfo,
		RhiMemoryCategory::RayTracing,
		RhiMemoryResidencyClass::HostUpload,
		debugName != nullptr ? std::wstring_view(debugName) : std::wstring_view(L"RHI_RayTracingShaderTable"),
		capabilities.ShaderTableAlignmentInBytes);

	const bool bTableBufferAvailableBuffer = allocation != nullptr && allocation->Native.Buffer != VK_NULL_HANDLE;
	const bool bTableBufferAvailable = bTableBufferAvailableBuffer && (allocation->Native.BufferDeviceAddress != 0);
	const bool bTableBytesWritten = bTableBufferAvailable && memoryAllocator.WriteAllocation(*allocation, bytes.data(), bytes.size());

	if (!bTableBytesWritten)
	{
		throw Diagnostics::Error("Vulkan shader-table allocation or upload failed.");
	}
	return allocation;
}

VulkanRayTracingShaderTable::VulkanRayTracingShaderTable(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, const RayTracingShaderTableDesc& desc) :
	RayTracingShaderTable(desc),
	m_memoryAllocator(&memoryAllocator)
{
	const auto* pipeline = dynamic_cast<const VulkanRayTracingPipeline*>(desc.Pipeline);
	const RhiRayTracingCapabilities capabilities = rhi.GetRayTracingCapabilities();
	if (pipeline == nullptr || !capabilities.bSupportsRayTracingPipeline || rhi.GetRayTracingShaderGroupHandles() == nullptr)
	{
		throw Diagnostics::Error("Vulkan shader-table creation requires a ready Vulkan pipeline.");
	}
	const std::vector<std::byte> groupHandles = QueryShaderGroupHandles(rhi, *pipeline, capabilities);

	const RhiRayTracingShaderTablePackingRules packingRules{
		.IdentifierSizeInBytes = capabilities.ShaderGroupHandleSizeInBytes,
		.RecordAlignmentInBytes = capabilities.ShaderTableRecordAlignmentInBytes,
		.TableAlignmentInBytes = capabilities.ShaderTableAlignmentInBytes,
		.MaximumRecordStrideInBytes = capabilities.MaxShaderTableRecordStrideInBytes
	};

	const auto table = RhiRayTracingShaderTablePacking::Pack(desc, packingRules, [&](std::string_view exportName)
	{
		const auto group = pipeline->FindShaderGroup(exportName);
		if (group >= pipeline->GetShaderGroupCount())
		{
			return std::span<const std::byte>{};
		}
		const auto offset = static_cast<std::size_t>(group) * capabilities.ShaderGroupHandleSizeInBytes;
		return std::span(groupHandles).subspan(offset, capabilities.ShaderGroupHandleSizeInBytes);
	});
	SetLayout(table.Regions, table.Bytes.size());

	m_allocation = UploadShaderTable(memoryAllocator, table.Bytes, capabilities, desc.DebugName);
}

VulkanRayTracingShaderTable::~VulkanRayTracingShaderTable() noexcept
{
	if (m_allocation != nullptr)
	{
		m_memoryAllocator->QueueDestroyResource(std::move(m_allocation));
	}
}
