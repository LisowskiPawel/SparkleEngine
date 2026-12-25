#pragma once

#include <span>
#include <string>

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "Vulkan/Pipeline/VulkanPipelineLayout.h"
#include "Vulkan/VulkanIncludes.h"

#include <optional>

class VulkanDevice;

class VulkanPipeline final : public RhiPipeline
{
public:
	VulkanPipeline(VulkanDevice& device, const RhiGraphicsPipelineDesc& desc);
	VulkanPipeline(VulkanDevice& device, const RhiComputePipelineDesc& desc);
	~VulkanPipeline() noexcept override;

	VulkanPipeline(const VulkanPipeline&) = delete;
	VulkanPipeline& operator=(const VulkanPipeline&) = delete;
	VulkanPipeline(VulkanPipeline&&) = delete;
	VulkanPipeline& operator=(VulkanPipeline&&) = delete;

	VkPipeline GetPipeline() const noexcept { return m_pipeline; }

	VkPipelineLayout GetPipelineLayout() const noexcept;

	VkPipelineBindPoint GetBindPoint() const noexcept { return m_bindPoint; }

private:
	void CreateGraphicsPipeline(VulkanDevice& device, const RhiGraphicsPipelineDesc& desc, std::span<const VkPipelineShaderStageCreateInfo> shaderStages, const std::string& debugName);

	VkDevice m_device = VK_NULL_HANDLE;
	VkPipeline m_pipeline = VK_NULL_HANDLE;
	std::optional<VulkanPipelineLayout> m_pipelineLayout;
	VkPipelineBindPoint m_bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
};
