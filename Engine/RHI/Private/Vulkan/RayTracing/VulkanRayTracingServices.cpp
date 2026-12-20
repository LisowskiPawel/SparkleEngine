#include "Vulkan/RayTracing/VulkanRayTracingServices.h"
#include "Vulkan/RayTracing/VulkanRayTracingShaderTable.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Validation/RhiContract.h"
#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <memory>

VkAccelerationStructureTypeKHR VulkanRayTracingServices::ToVkAccelerationStructureType(ERhiRayTracingAccelerationStructureType type) noexcept
{
	switch (type)
	{
		case ERhiRayTracingAccelerationStructureType::TopLevel:
			return VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		case ERhiRayTracingAccelerationStructureType::BottomLevel:
		default:
			return VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
	}
}

VulkanRayTracingServices::VulkanRayTracingServices(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
	m_rhi(&rhi),
	m_memoryAllocator(&memoryAllocator),
	m_tlasServices(rhi, memoryAllocator)
{
}

RhiTlasService& VulkanRayTracingServices::GetTlasService() noexcept
{
	return m_tlasServices;
}

const RhiTlasService& VulkanRayTracingServices::GetTlasService() const noexcept
{
	return m_tlasServices;
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanRayTracingServices::GetBottomLevelAccelerationStructurePrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	const bool bSizingUnavailableCapabilities = m_rhi == nullptr || !m_rhi->GetRayTracingCapabilities().bSupportsAccelerationStructure;
	const bool bBlasSizingUnavailableBuildSizes = bSizingUnavailableCapabilities || (m_rhi->GetAccelerationStructureBuildSizes() == nullptr);
	const bool bBlasSizingUnavailable = bBlasSizingUnavailableBuildSizes || (!RhiContract::IsRayTracingGeometryDescUsable(geometry));

	if (bBlasSizingUnavailable)
	{
		return {};
	}

	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry);
	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(nativeGeometry, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR);

	const std::uint32_t primitiveCount = geometry.IndexCount / 3u;
	VkAccelerationStructureBuildSizesInfoKHR nativeInfo{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
	m_rhi->GetAccelerationStructureBuildSizes()(m_rhi->GetDevice(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &nativeInfo);

	return RhiRayTracingAccelerationStructurePrebuildInfo{
		.ResultDataMaxSizeInBytes = nativeInfo.accelerationStructureSize,
		.ScratchDataSizeInBytes = nativeInfo.buildScratchSize,
		.UpdateScratchDataSizeInBytes = nativeInfo.updateScratchSize
	};
}

RhiOwnedResourceHandle VulkanRayTracingServices::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const std::uint64_t scratchAlignment = m_rhi != nullptr ? m_rhi->GetRayTracingCapabilities().ScratchBufferByteAlignment : 0;
	const bool bScratchInputsMemoryAllocator = m_rhi == nullptr || m_memoryAllocator == nullptr;
	const bool bScratchInputsTracingCapabilities = bScratchInputsMemoryAllocator || (!m_rhi->GetRayTracingCapabilities().bSupportsAccelerationStructure);
	const bool bInvalidBlasScratchInputs = bScratchInputsTracingCapabilities || (!RhiContract::IsRayTracingBufferSizeUsable(sizeInBytes, scratchAlignment));

	if (bInvalidBlasScratchInputs)
	{
		return {};
	}

	const RhiBufferResourceDesc desc{.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true};
	const VkBufferCreateInfo bufferCreateInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

	std::unique_ptr<VulkanGpuAllocationRecord> record = m_memoryAllocator->CreateBuffer(
		bufferCreateInfo,
		RhiMemoryCategory::RayTracing,
		RhiMemoryResidencyClass::DeviceLocal,
		debugName.empty() ? L"RayTracingScratch" : debugName,
		scratchAlignment);

	return record != nullptr ? MakeVulkanOwnedResourceHandle(std::move(record)) : RhiOwnedResourceHandle{};
}

RhiOwnedResourceHandle VulkanRayTracingServices::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, ERhiRayTracingAccelerationStructureType type, std::wstring_view debugName)
{
	const std::uint64_t asAlignment = m_rhi != nullptr ? m_rhi->GetRayTracingCapabilities().AccelerationStructureByteAlignment : 0;
	const bool bStorageInputsMemoryAllocator = m_rhi == nullptr || m_memoryAllocator == nullptr;
	const bool bStorageInputsTracingCapabilities = bStorageInputsMemoryAllocator || (!m_rhi->GetRayTracingCapabilities().bSupportsAccelerationStructure);
	const bool bStorageInputsStructure = bStorageInputsTracingCapabilities || (m_rhi->GetCreateAccelerationStructure() == nullptr);
	const bool bInvalidStorageInputsDeviceAddress = bStorageInputsStructure || (m_rhi->GetAccelerationStructureDeviceAddress() == nullptr);
	const bool bInvalidBlasStorageInputs = bInvalidStorageInputsDeviceAddress || (!RhiContract::IsRayTracingBufferSizeUsable(sizeInBytes, asAlignment));

	if (bInvalidBlasStorageInputs)
	{
		return {};
	}

	const VkAccelerationStructureTypeKHR nativeType = ToVkAccelerationStructureType(type);
	const RhiBufferResourceDesc desc{.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true};

	const VkBufferCreateInfo bufferCreateInfo = VulkanTypeConversions::BuildBufferCreateInfo(
		desc,
		VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

	std::unique_ptr<VulkanGpuAllocationRecord> record = m_memoryAllocator->CreateBuffer(
		bufferCreateInfo,
		RhiMemoryCategory::RayTracing,
		RhiMemoryResidencyClass::DeviceLocal,
		debugName.empty() ? L"RayTracingAccelerationStructure" : debugName,
		asAlignment);

	if (record == nullptr || record->Native.Buffer == VK_NULL_HANDLE)
	{
		return {};
	}

	const VkAccelerationStructureCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
		.pNext = nullptr,
		.createFlags = 0,
		.buffer = record->Native.Buffer,
		.offset = 0,
		.size = sizeInBytes,
		.type = nativeType,
		.deviceAddress = 0
	};

	VkAccelerationStructureKHR accelerationStructure = VK_NULL_HANDLE;
	const VkResult result = m_rhi->GetCreateAccelerationStructure()(m_rhi->GetDevice(), &createInfo, nullptr, &accelerationStructure);
	if (!VulkanResult::Succeeded(result) || accelerationStructure == VK_NULL_HANDLE)
	{
		return {};
	}

	record->Native.AccelerationStructure = accelerationStructure;
	record->Native.AccelerationStructureType = nativeType;

	const VkAccelerationStructureDeviceAddressInfoKHR addressInfo{
		.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
		.pNext = nullptr,
		.accelerationStructure = accelerationStructure
	};

	record->Native.DeviceAddress = m_rhi->GetAccelerationStructureDeviceAddress()(m_rhi->GetDevice(), &addressInfo);
	SetVulkanAllocationRecordDebugName(*record, debugName.empty() ? L"RayTracingAccelerationStructure" : debugName);
	return record->Native.DeviceAddress != 0 ? MakeVulkanOwnedResourceHandle(std::move(record)) : RhiOwnedResourceHandle{};
}

std::unique_ptr<RayTracingShaderTable> VulkanRayTracingServices::CreateRayTracingShaderTable(const RayTracingShaderTableDesc& desc)
{
	if (m_rhi == nullptr || m_memoryAllocator == nullptr || !m_rhi->GetRayTracingCapabilities().bSupportsRayTracingPipeline)
	{
		throw Diagnostics::Error("Vulkan ray-tracing shader-table creation requires complete pipeline readiness.");
	}
	return std::make_unique<VulkanRayTracingShaderTable>(*m_rhi, *m_memoryAllocator, desc);
}
