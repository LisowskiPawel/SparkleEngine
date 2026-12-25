#include "Vulkan/RayTracing/VulkanRayTracingService.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Validation/RhiValidation.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/RayTracing/VulkanRayTracingShaderTable.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>

static_assert(sizeof(RhiRayTracingInstanceDesc) == sizeof(VkAccelerationStructureInstanceKHR));
static_assert(offsetof(RhiRayTracingInstanceDesc, AccelerationStructure) == offsetof(VkAccelerationStructureInstanceKHR, accelerationStructureReference));
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable) == VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceOpaque) == VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceNonOpaque) == VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR);

VulkanRayTracingService::VulkanRayTracingService(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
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
	device.GetRayTracingFunctions().GetAccelerationStructureBuildSizes(device.GetNativeDevice(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &sizes);
	return {.ResultDataMaxSizeInBytes = sizes.accelerationStructureSize, .ScratchDataSizeInBytes = sizes.buildScratchSize, .UpdateScratchDataSizeInBytes = sizes.updateScratchSize};
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanRayTracingService::GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	if (!m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure || !RhiValidation::IsRayTracingGeometryDescUsable(geometry))
	{
		return {};
	}
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry);
	return QueryBuildSizes(m_device, nativeGeometry, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, RhiTlasBuildMode::Build, geometry.IndexCount / 3u);
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanRayTracingService::GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		return {};
	}
	const auto mode = HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate) ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;
	const auto instanceGeometry = VulkanTypeConversions::BuildInstanceGeometry();
	return QueryBuildSizes(m_device, instanceGeometry, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, mode, std::max(instanceCount, 1u));
}

RhiOwnedResourceHandle VulkanRayTracingService::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto capabilities = m_device.GetRayTracingCapabilities();
	if (!capabilities.bSupportsAccelerationStructure || !RhiValidation::IsRayTracingBufferSizeUsable(sizeInBytes, capabilities.ScratchBufferByteAlignment))
	{
		return {};
	}
	const auto createInfo = VulkanTypeConversions::BuildBufferCreateInfo({.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true}, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
	const VulkanMemoryRequest request{.MinimumAlignment = capabilities.ScratchBufferByteAlignment};
	return {m_memoryAllocator.CreateBuffer(createInfo, request, debugName.empty() ? L"RayTracingScratch" : debugName).release()};
}

RhiOwnedResourceHandle VulkanRayTracingService::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName)
{
	const auto capabilities = m_device.GetRayTracingCapabilities();
	if (!capabilities.bSupportsAccelerationStructure || !RhiValidation::IsRayTracingBufferSizeUsable(sizeInBytes, capabilities.AccelerationStructureByteAlignment))
	{
		return {};
	}
	const auto structureName = debugName.empty() ? L"RayTracingAccelerationStructure" : debugName;
	const auto bufferInfo = VulkanTypeConversions::BuildBufferCreateInfo(
		{.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true},
		VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
	auto record = m_memoryAllocator.CreateBuffer(bufferInfo, {.MinimumAlignment = capabilities.AccelerationStructureByteAlignment}, structureName);
	if (record == nullptr)
	{
		return {};
	}

	auto& native = record->Native;
	native.AccelerationStructureType = type == RhiRayTracingAccelerationStructureType::TopLevel ? VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR : VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
	const VkAccelerationStructureCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
		.buffer = native.Buffer,
		.size = sizeInBytes,
		.type = native.AccelerationStructureType
	};
	const auto& functions = m_device.GetRayTracingFunctions();
	if (!VulkanResult::Succeeded(functions.CreateAccelerationStructure(m_device.GetNativeDevice(), &createInfo, nullptr, &native.AccelerationStructure)))
	{
		return {};
	}
	const VkAccelerationStructureDeviceAddressInfoKHR addressInfo{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR, .accelerationStructure = native.AccelerationStructure};
	native.AccelerationStructureAddress = functions.GetAccelerationStructureDeviceAddress(m_device.GetNativeDevice(), &addressInfo);
	m_device.SetObjectName(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, native.AccelerationStructure, Strings::ToNarrow(structureName));
	return {record.release()};
}

std::unique_ptr<RhiRayTracingShaderTable> VulkanRayTracingService::CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc)
{
	return std::make_unique<VulkanRayTracingShaderTable>(m_device, m_memoryAllocator, desc);
}
