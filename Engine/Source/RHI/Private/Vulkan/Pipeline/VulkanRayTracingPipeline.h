#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "Vulkan/Pipeline/VulkanPipelineLayout.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class VulkanDevice;

class VulkanRayTracingPipeline final : public RhiRayTracingPipeline
{
public:
	VulkanRayTracingPipeline(VulkanDevice& device, const RhiRayTracingPipelineDesc& desc);
	~VulkanRayTracingPipeline() noexcept override;

	VkPipeline GetPipeline() const noexcept { return m_pipeline; }

	VkPipelineLayout GetPipelineLayout() const noexcept;
	std::uint32_t FindShaderGroup(std::string_view exportName) const noexcept;

	std::uint32_t GetShaderGroupCount() const noexcept { return static_cast<std::uint32_t>(m_groupNames.size()); }

private:
	VkDevice m_device = VK_NULL_HANDLE;

	VkPipeline m_pipeline = VK_NULL_HANDLE;
	std::optional<VulkanPipelineLayout> m_pipelineLayout;
	std::vector<std::string> m_groupNames;
};
