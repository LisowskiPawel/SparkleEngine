// Builds the Vulkan ray-tracing pipeline from shader stages and shader groups and resolves its shader identifiers.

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

	VkPipelineLayout GetPipelineLayout() const noexcept
	{
		auto pipelineLayout = m_pipelineLayout->Get();
		return pipelineLayout;
	}

	std::span<const std::byte> FindShaderIdentifier(std::string_view exportName) const noexcept override;

private:
	void LoadGroupHandles();

	const VulkanDevice& m_device;

	VkPipeline m_pipeline = VK_NULL_HANDLE;
	std::optional<VulkanPipelineLayout> m_pipelineLayout;
	std::vector<std::string> m_groupNames;
	// One shader group handle for each name.
	std::vector<std::byte> m_groupHandles;
};
