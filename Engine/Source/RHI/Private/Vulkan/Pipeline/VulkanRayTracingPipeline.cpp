// Builds the Vulkan ray-tracing pipeline from shader stages and shader groups and resolves its shader identifiers.

#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"

#include "RHI/Public/Shaders/ResolvedShader.h"
#include "Vulkan/Pipeline/VulkanShaderModule.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <span>
#include <unordered_map>

class VulkanRayTracingPipelineAssembly final
{
public:
	VulkanRayTracingPipelineAssembly(VulkanDevice& device, const RhiRayTracingPipelineDesc& desc, std::string_view debugName, std::vector<std::string>& groupNames)
	{
		BuildShaderStages(device, desc, debugName);
		BuildGeneralGroups(desc, groupNames);
		BuildHitGroups(desc, groupNames);
	}

	VulkanRayTracingPipelineAssembly(const VulkanRayTracingPipelineAssembly&) = delete;
	VulkanRayTracingPipelineAssembly& operator=(const VulkanRayTracingPipelineAssembly&) = delete;
	VulkanRayTracingPipelineAssembly(VulkanRayTracingPipelineAssembly&&) = delete;
	VulkanRayTracingPipelineAssembly& operator=(VulkanRayTracingPipelineAssembly&&) = delete;

	std::span<const VkPipelineShaderStageCreateInfo> GetStages() const noexcept { return m_stages; }

	std::span<const VkRayTracingShaderGroupCreateInfoKHR> GetGroups() const noexcept { return m_groups; }

private:
	void BuildShaderStages(VulkanDevice& device, const RhiRayTracingPipelineDesc& desc, std::string_view debugName)
	{
		const auto shaderExportCount = desc.ShaderExports.size();
		m_modules.reserve(shaderExportCount);
		m_stages.reserve(desc.ShaderExports.size());
		for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
		{
			m_modules.emplace_back(device, shaderExport.Shader, debugName);
			const auto stageInfo = m_modules.back().BuildStageCreateInfo();
			m_stages.push_back(stageInfo);
			m_stageIndices.emplace(shaderExport.ExportName, static_cast<std::uint32_t>(m_stages.size() - 1));
		}
	}

	void BuildGeneralGroups(const RhiRayTracingPipelineDesc& desc, std::vector<std::string>& groupNames)
	{
		m_groups.reserve(desc.ShaderExports.size() + desc.HitGroups.size());
		for (std::uint32_t index = 0; index < desc.ShaderExports.size(); ++index)
		{
			const RhiRayTracingShaderExportDesc& shaderExport = desc.ShaderExports[index];
			const ShaderStage stage = shaderExport.Shader->Entry->Stage;
			const bool bUnsupportedStage = stage != ShaderStage::RayGeneration && stage != ShaderStage::Miss;
			if (bUnsupportedStage)
			{
				continue;
			}

			m_groups.push_back(
				VkRayTracingShaderGroupCreateInfoKHR{
					.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR,
					.pNext = nullptr,
					.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR,
					.generalShader = index,
					.closestHitShader = VK_SHADER_UNUSED_KHR,
					.anyHitShader = VK_SHADER_UNUSED_KHR,
					.intersectionShader = VK_SHADER_UNUSED_KHR,
					.pShaderGroupCaptureReplayHandle = nullptr});

			groupNames.emplace_back(shaderExport.ExportName);
		}
	}

	void BuildHitGroups(const RhiRayTracingPipelineDesc& desc, std::vector<std::string>& groupNames)
	{
		const auto stageIndex = [this](std::string_view name)
		{
			const auto found = m_stageIndices.find(name);
			const auto result = found != m_stageIndices.end() ? found->second : VK_SHADER_UNUSED_KHR;
			return result;
		};

		for (const RhiRayTracingHitGroupDesc& hitGroup : desc.HitGroups)
		{
			const std::uint32_t closestHitShader = stageIndex(hitGroup.ClosestHitExport);
			const std::uint32_t anyHitShader = stageIndex(hitGroup.AnyHitExport);

			m_groups.push_back(
				VkRayTracingShaderGroupCreateInfoKHR{
					.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR,
					.pNext = nullptr,
					.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR,
					.generalShader = VK_SHADER_UNUSED_KHR,
					.closestHitShader = closestHitShader,
					.anyHitShader = anyHitShader,
					.intersectionShader = VK_SHADER_UNUSED_KHR,
					.pShaderGroupCaptureReplayHandle = nullptr});

			groupNames.emplace_back(hitGroup.ExportName);
		}
	}

	std::vector<VulkanShaderModule> m_modules;
	std::vector<VkPipelineShaderStageCreateInfo> m_stages;
	std::unordered_map<std::string_view, std::uint32_t> m_stageIndices;
	std::vector<VkRayTracingShaderGroupCreateInfoKHR> m_groups;
};

static VkPipeline CreateVulkanRayTracingPipeline(
	VulkanDevice& device,
	const RhiRayTracingPipelineDesc& desc,
	VkPipelineLayout pipelineLayout,
	std::string_view debugName,
	std::vector<std::string>& groupNames)
{
	VulkanRayTracingPipelineAssembly assembly(device, desc, debugName, groupNames);
	VkPipeline pipeline = VK_NULL_HANDLE;

	const VkRayTracingPipelineCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR,
		.pNext = nullptr,
		.flags = 0,
		.stageCount = static_cast<std::uint32_t>(assembly.GetStages().size()),
		.pStages = assembly.GetStages().data(),
		.groupCount = static_cast<std::uint32_t>(assembly.GetGroups().size()),
		.pGroups = assembly.GetGroups().data(),
		.maxPipelineRayRecursionDepth = desc.MaxRecursionDepth,
		.pLibraryInfo = nullptr,
		.pLibraryInterface = nullptr,
		.pDynamicState = nullptr,
		.layout = pipelineLayout,
		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1};

	const auto nativeDevice = device.GetNativeDevice();
	const VkResult result = device.GetRayTracingFunctions().CreateRayTracingPipelines(nativeDevice, VK_NULL_HANDLE, VK_NULL_HANDLE, 1, &createInfo, nullptr, &pipeline);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		const auto failure = VulkanResult::FormatFailure("vkCreateRayTracingPipelinesKHR", result);
		throw Diagnostics::Error(failure);
	}

	return pipeline;
}

VulkanRayTracingPipeline::VulkanRayTracingPipeline(VulkanDevice& device, const RhiRayTracingPipelineDesc& desc) :
	RhiRayTracingPipeline(desc, device.GetRayTracingCapabilities()),
	m_device(device)
{
	const std::string debugName = desc.DebugName != nullptr ? Strings::ToNarrow(desc.DebugName) : "VulkanRayTracingPipeline";
	m_pipelineLayout.emplace(device, desc.GlobalBindingLayout, debugName);

	const auto& pipelineLayout = GetPipelineLayout();
	m_pipeline = CreateVulkanRayTracingPipeline(device, desc, pipelineLayout, debugName, m_groupNames);
	device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, m_pipeline, debugName);
	LoadGroupHandles();
}

VulkanRayTracingPipeline::~VulkanRayTracingPipeline() noexcept
{
	const auto nativeDevice = m_device.GetNativeDevice();
	vkDestroyPipeline(nativeDevice, m_pipeline, nullptr);
}

void VulkanRayTracingPipeline::LoadGroupHandles()
{
	const auto groupCount = static_cast<std::uint32_t>(m_groupNames.size());
	const std::uint32_t handleSize = m_device.GetRayTracingCapabilities().ShaderGroupHandleSizeInBytes;
	const auto getHandles = m_device.GetRayTracingFunctions().GetRayTracingShaderGroupHandles;
	m_groupHandles.resize(std::size_t{groupCount} * handleSize);
	const auto nativeDevice = m_device.GetNativeDevice();
	const auto groupHandleCount = m_groupHandles.size();
	auto* const groupHandlesData = m_groupHandles.data();
	const VkResult result = getHandles(nativeDevice, m_pipeline, 0, groupCount, groupHandleCount, groupHandlesData);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		const auto failure = VulkanResult::FormatFailure("vkGetRayTracingShaderGroupHandlesKHR", result);
		throw Diagnostics::Error(failure);
	}
}

std::span<const std::byte> VulkanRayTracingPipeline::FindShaderIdentifier(std::string_view exportName) const noexcept
{
	const auto name = std::ranges::find(m_groupNames, exportName);
	const bool bMissingName = name == m_groupNames.end();
	if (bMissingName)
	{
		return {};
	}

	const std::size_t handleSize = m_groupHandles.size() / m_groupNames.size();
	const auto groupIndex = static_cast<std::size_t>(name - m_groupNames.begin());
	auto shaderIdentifier = std::span(m_groupHandles).subspan(groupIndex * handleSize, handleSize);
	return shaderIdentifier;
}
