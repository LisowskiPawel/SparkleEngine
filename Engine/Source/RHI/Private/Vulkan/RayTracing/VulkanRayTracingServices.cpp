#include "Vulkan/RayTracing/VulkanRayTracingServices.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Validation/RhiContract.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanRhi.h"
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

VulkanRayTracingServices::VulkanRayTracingServices(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
	m_rhi(rhi),
	m_memoryAllocator(memoryAllocator)
{
}

static RhiRayTracingAccelerationStructurePrebuildInfo QueryBuildSizes(
	const VulkanRhi& rhi,
	const VkAccelerationStructureGeometryKHR& geometry,
	VkAccelerationStructureTypeKHR type,
	ERhiTlasBuildMode mode,
	std::uint32_t primitiveCount) noexcept
{
	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(geometry, type, mode);
	VkAccelerationStructureBuildSizesInfoKHR sizes{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
	rhi.GetRayTracingFunctions().GetAccelerationStructureBuildSizes(rhi.GetDevice(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &sizes);
	return {.ResultDataMaxSizeInBytes = sizes.accelerationStructureSize, .ScratchDataSizeInBytes = sizes.buildScratchSize, .UpdateScratchDataSizeInBytes = sizes.updateScratchSize};
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanRayTracingServices::GetBottomLevelAccelerationStructurePrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	if (!m_rhi.GetRayTracingCapabilities().bSupportsAccelerationStructure || !RhiContract::IsRayTracingGeometryDescUsable(geometry))
	{
		return {};
	}
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry);
	return QueryBuildSizes(m_rhi, nativeGeometry, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, ERhiTlasBuildMode::Build, geometry.IndexCount / 3u);
}

RhiRayTracingAccelerationStructurePrebuildInfo VulkanRayTracingServices::GetTlasPrebuildInfo(std::uint32_t instanceCount, ERhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_rhi.GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		return {};
	}
	const auto mode = HasFlag(buildFlags, ERhiTlasBuildFlags::AllowUpdate) ? ERhiTlasBuildMode::BuildAllowUpdate : ERhiTlasBuildMode::Build;
	const auto instanceGeometry = VulkanTypeConversions::BuildInstanceGeometry();
	return QueryBuildSizes(m_rhi, instanceGeometry, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, mode, std::max(instanceCount, 1u));
}

RhiOwnedResourceHandle VulkanRayTracingServices::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto capabilities = m_rhi.GetRayTracingCapabilities();
	if (!capabilities.bSupportsAccelerationStructure || !RhiContract::IsRayTracingBufferSizeUsable(sizeInBytes, capabilities.ScratchBufferByteAlignment))
	{
		return {};
	}
	const auto createInfo = VulkanTypeConversions::BuildBufferCreateInfo({.SizeInBytes = sizeInBytes, .bAllowUnorderedAccess = true}, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
	const VulkanMemoryRequest request{.MinimumAlignment = capabilities.ScratchBufferByteAlignment};
	return {m_memoryAllocator.CreateBuffer(createInfo, request, debugName.empty() ? L"RayTracingScratch" : debugName).release()};
}

RhiOwnedResourceHandle VulkanRayTracingServices::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, ERhiRayTracingAccelerationStructureType type, std::wstring_view debugName)
{
	const auto capabilities = m_rhi.GetRayTracingCapabilities();
	if (!capabilities.bSupportsAccelerationStructure || !RhiContract::IsRayTracingBufferSizeUsable(sizeInBytes, capabilities.AccelerationStructureByteAlignment))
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
	native.AccelerationStructureType = type == ERhiRayTracingAccelerationStructureType::TopLevel ? VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR : VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
	const VkAccelerationStructureCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
		.buffer = native.Buffer,
		.size = sizeInBytes,
		.type = native.AccelerationStructureType
	};
	const auto& functions = m_rhi.GetRayTracingFunctions();
	if (!VulkanResult::Succeeded(functions.CreateAccelerationStructure(m_rhi.GetDevice(), &createInfo, nullptr, &native.AccelerationStructure)))
	{
		return {};
	}
	const VkAccelerationStructureDeviceAddressInfoKHR addressInfo{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR, .accelerationStructure = native.AccelerationStructure};
	native.AccelerationStructureAddress = functions.GetAccelerationStructureDeviceAddress(m_rhi.GetDevice(), &addressInfo);
	m_rhi.SetObjectName(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, native.AccelerationStructure, Strings::ToNarrow(structureName));
	return {record.release()};
}

std::unique_ptr<RayTracingShaderTable> VulkanRayTracingServices::CreateRayTracingShaderTable(const RayTracingShaderTableDesc& desc)
{
	return std::make_unique<VulkanRayTracingShaderTable>(m_rhi, m_memoryAllocator, desc);
}
