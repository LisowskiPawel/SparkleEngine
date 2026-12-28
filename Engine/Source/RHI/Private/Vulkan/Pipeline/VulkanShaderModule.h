// Owns a Vulkan shader module for as long as a pipeline is being created from it.

#pragma once

#include "RHI/Public/Shaders/ShaderStage.h"
#include "Vulkan/VulkanIncludes.h"

#include <string>
#include <string_view>

class VulkanDevice;
struct ResolvedShader;

class VulkanShaderModule final
{
public:
	VulkanShaderModule() = default;

	VulkanShaderModule(VulkanDevice& device, const ResolvedShader* resolvedShader, std::string_view pipelineName);
	~VulkanShaderModule() noexcept;

	VulkanShaderModule(const VulkanShaderModule&) = delete;
	VulkanShaderModule& operator=(const VulkanShaderModule&) = delete;
	VulkanShaderModule(VulkanShaderModule&& other) noexcept;
	VulkanShaderModule& operator=(VulkanShaderModule&& other) noexcept;

	bool IsValid() const noexcept
	{
		const bool bValid = m_module != VK_NULL_HANDLE;
		return bValid;
	}

	explicit operator bool() const noexcept
	{
		const bool bValid = IsValid();
		return bValid;
	}

	VkPipelineShaderStageCreateInfo BuildStageCreateInfo() const noexcept;

private:
	void Reset() noexcept;

	VkDevice m_device = VK_NULL_HANDLE;
	VkShaderModule m_module = VK_NULL_HANDLE;
	ShaderStage m_stage = ShaderStage::Count;
	std::string m_entryPoint = "main";
};
