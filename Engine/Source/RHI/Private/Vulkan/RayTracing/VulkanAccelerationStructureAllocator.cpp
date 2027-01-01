// Sizes and creates Vulkan acceleration structures and their scratch memory.

#include "Vulkan/RayTracing/VulkanAccelerationStructureAllocator.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

static_assert(sizeof(RhiRayTracingInstanceDesc) == sizeof(VkAccelerationStructureInstanceKHR));
static_assert(offsetof(RhiRayTracingInstanceDesc, AccelerationStructure) == offsetof(VkAccelerationStructureInstanceKHR, accelerationStructureReference));
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable) == VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceNonOpaque) == VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR);

VulkanAccelerationStructureAllocator::VulkanAccelerationStructureAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiAccelerationStructureAllocator(capabilities),
	m_device(device),
	m_memoryAllocator(memoryAllocator)
{
}

static RhiRayTracingAccelerationStructurePrebuildInfo QueryBuildSizes(
	const VulkanDevice& device,
	const VkAccelerationStructureGeometryKHR& geometry,
	VkAccelerationStructureTypeKHR type,
	RhiTlasBuildMode mode,
	std::uint32_t primitiveCount) noexcept
{
	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(geometry, type, mode);
	VkAccelerationStructureBuildSizesInfoKHR sizes{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
	const auto nativeDevice = device.GetNativeDevice();
	device.GetRayTracingFunctions().GetAccelerationStructureBuildSizes(nativeDevice, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &sizes);

	RhiRayTracingAccelerationStructurePrebuildInfo queryBuildSizes = {
		.ResultDataMaxSizeInBytes = sizes.accelerationStructureSize,
		.ScratchDataSizeInBytes = sizes.buildScratchSize,
		.UpdateScratchDataSizeInBytes = sizes.updateScratchSize};
	return queryBuildSizes;
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanAccelerationStructureAllocator::QueryBlasSizes(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry);
	auto queryBlasSizes = QueryBuildSizes(m_device, nativeGeometry, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, RhiTlasBuildMode::Build, geometry.IndexCount / 3u);
	return queryBlasSizes;
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanAccelerationStructureAllocator::QueryTlasSizes(std::uint32_t instanceCount, RhiTlasBuildMode buildMode) const noexcept
{
	const auto instanceGeometry = VulkanTypeConversions::BuildInstanceGeometry();
	auto queryTlasSizes = QueryBuildSizes(m_device, instanceGeometry, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, buildMode, instanceCount);
	return queryTlasSizes;
}

std::unique_ptr<GpuAllocationRecord> VulkanAccelerationStructureAllocator::CreateScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto createInfo = VulkanTypeConversions::BuildBufferCreateInfo({.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true}, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
	const VulkanMemoryRequest request{.MinimumAlignment = m_device.GetRayTracingCapabilities().ScratchBufferByteAlignment};
	auto scratchBuffer = m_memoryAllocator.CreateBuffer(createInfo, request, debugName);
	return scratchBuffer;
}

std::unique_ptr<GpuAllocationRecord> VulkanAccelerationStructureAllocator::CreateAccelerationStructure(
	std::uint64_t sizeInBytes,
	RhiRayTracingAccelerationStructureType type,
	std::wstring_view debugName)
{
	const auto bufferInfo = VulkanTypeConversions::BuildBufferCreateInfo(
		{.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true},
		VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
	const VulkanMemoryRequest request{.MinimumAlignment = m_device.GetRayTracingCapabilities().AccelerationStructureByteAlignment};
	std::unique_ptr<VulkanGpuAllocationRecord> record = m_memoryAllocator.CreateBuffer(bufferInfo, request, debugName);
	const bool bMissingRecord = record == nullptr;
	if (bMissingRecord)
	{
		return nullptr;
	}

	auto& native = record->Native;
	native.AccelerationStructureType = type == RhiRayTracingAccelerationStructureType::TopLevel ? VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR : VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;

	const VkAccelerationStructureCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
		.buffer = native.Buffer,
		.size = sizeInBytes,
		.type = native.AccelerationStructureType};

	const auto& functions = m_device.GetRayTracingFunctions();
	const auto nativeDevice = m_device.GetNativeDevice();
	const auto createResult = functions.CreateAccelerationStructure(nativeDevice, &createInfo, nullptr, &native.AccelerationStructure);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(createResult);
	if (!bVulkanResultSucceeded)
	{
		return nullptr;
	}

	const VkAccelerationStructureDeviceAddressInfoKHR addressInfo{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR, .accelerationStructure = native.AccelerationStructure};
	record->AccelerationStructureAddress = functions.GetAccelerationStructureDeviceAddress(nativeDevice, &addressInfo);

	const std::string debugNameText = Strings::ToNarrow(debugName);
	m_device.SetObjectName(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, native.AccelerationStructure, debugNameText);
	return record;
}
