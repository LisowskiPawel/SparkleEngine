#pragma once

#include "Device/RenderHardwareInterface.h"
#include "Vulkan/VulkanIncludes.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Samplers/RhiSamplerDesc.h"

#include <vector>

class VulkanDescriptorService;
class VulkanRhi;

class VulkanSamplerLibrary final
{
public:
	VulkanSamplerLibrary(VulkanRhi& rhi, VulkanDescriptorService& descriptorService) noexcept;
	~VulkanSamplerLibrary() noexcept;

	VulkanSamplerLibrary(const VulkanSamplerLibrary&) = delete;
	VulkanSamplerLibrary& operator=(const VulkanSamplerLibrary&) = delete;
	VulkanSamplerLibrary(VulkanSamplerLibrary&&) = delete;
	VulkanSamplerLibrary& operator=(VulkanSamplerLibrary&&) = delete;

	RhiDescriptorTableBinding GetSharedSamplerBinding(const RhiSamplerDesc& samplerDesc) noexcept;
	static VkSampler CreateSampler(const VulkanRhi& rhi, const RhiSamplerDesc& desc) noexcept;

private:
	struct SamplerRecord final
	{
		RhiSamplerDesc Desc = {};
		VkSampler Sampler = VK_NULL_HANDLE;
		RhiDescriptorTableHandle Table = {};
	};

	static VkFilter ToVkFilter(RhiSamplerMinMagFilter filter) noexcept;
	static VkSamplerMipmapMode ToVkMipmapMode(RhiSamplerMipFilter filter) noexcept;
	static VkSamplerAddressMode ToVkAddressMode(RhiSamplerAddressMode mode) noexcept;


	VulkanRhi& m_rhi;
	VulkanDescriptorService& m_descriptorService;
	std::vector<SamplerRecord> m_samplerRecords;
};
