// Owns a Vulkan shader module for as long as a pipeline is being created from it.

#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Pipeline/VulkanShaderModule.h"

#include "Vulkan/VulkanTypeConversions.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "RHI/Public/Shaders/ResolvedShader.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanShaderModuleLogger, "RHI.Vulkan.ShaderModule");

VulkanShaderModule::VulkanShaderModule(VulkanDevice& device, const ResolvedShader* resolvedShader, std::string_view pipelineName) :
	m_device(device.GetNativeDevice())
{
	const bool bInvalidShader = resolvedShader == nullptr || !resolvedShader->IsValid();
	if (bInvalidShader)
	{
		return;
	}

	const ResolvedShader& shader = *resolvedShader;
	const bool bNotSpirV = shader.Entry->BinaryFormat != ShaderBinaryFormat::SpirV;
	if (bNotSpirV)
	{
		const auto shaderStagePrefix = GetShaderStagePrefix(shader.Entry->Stage);
		const auto failureMessage = std::format("Pipeline '{}' received non-SPIR-V code for shader stage '{}'", pipelineName, shaderStagePrefix);
		Diagnostics::Fatal(g_vulkanShaderModuleLogger, __FILE__, __LINE__, failureMessage);
	}

	const ShaderBytecode bytecode = shader.GetBytecode();
	const bool bInvalidBytecode = !bytecode.IsValid() || (bytecode.Size % sizeof(std::uint32_t)) != 0;
	if (bInvalidBytecode)
	{
		const auto shaderStagePrefix = GetShaderStagePrefix(shader.Entry->Stage);
		const auto failureMessage = std::format("Pipeline '{}' has invalid cooked SPIR-V bytecode for stage '{}'", pipelineName, shaderStagePrefix);
		Diagnostics::Fatal(g_vulkanShaderModuleLogger, __FILE__, __LINE__, failureMessage);
	}

	const std::string_view entryPoint = shader.Map->ResolveString(shader.Entry->EntryPoint);
	const bool bEntryPointEmpty = entryPoint.empty();
	if (!bEntryPointEmpty)
	{
		m_entryPoint.assign(entryPoint.begin(), entryPoint.end());
	}

	const VkShaderModuleCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.codeSize = bytecode.Size,
		.pCode = static_cast<const std::uint32_t*>(bytecode.Data)};

	const VkResult result = vkCreateShaderModule(m_device, &createInfo, nullptr, &m_module);
	VulkanResult::RequireSuccess(result, "vkCreateShaderModule", g_vulkanShaderModuleLogger);

	m_stage = shader.Entry->Stage;
	const auto shaderStagePrefix = GetShaderStagePrefix(m_stage);
	const std::string moduleName = std::format("{}:{}", pipelineName, shaderStagePrefix);

	device.SetObjectName(VK_OBJECT_TYPE_SHADER_MODULE, m_module, moduleName);
}

VulkanShaderModule::~VulkanShaderModule() noexcept
{
	Reset();
}

VulkanShaderModule::VulkanShaderModule(VulkanShaderModule&& other) noexcept
{
	*this = std::move(other);
}

VulkanShaderModule& VulkanShaderModule::operator=(VulkanShaderModule&& other) noexcept
{
	const bool bDifferentObject = this != &other;
	if (bDifferentObject)
	{
		Reset();
		m_device = other.m_device;
		m_module = other.m_module;
		m_stage = other.m_stage;
		m_entryPoint = std::move(other.m_entryPoint);
		other.m_device = VK_NULL_HANDLE;
		other.m_module = VK_NULL_HANDLE;
		other.m_stage = ShaderStage::Count;
	}

	return *this;
}

VkPipelineShaderStageCreateInfo VulkanShaderModule::BuildStageCreateInfo() const noexcept
{
	auto stageCreateInfo = VkPipelineShaderStageCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.stage = VulkanTypeConversions::ToVkShaderStage(m_stage),
		.module = m_module,
		.pName = m_entryPoint.c_str(),
		.pSpecializationInfo = nullptr};
	return stageCreateInfo;
}

void VulkanShaderModule::Reset() noexcept
{
	const bool bHasModule = m_device != VK_NULL_HANDLE && m_module != VK_NULL_HANDLE;
	if (bHasModule)
	{
		vkDestroyShaderModule(m_device, m_module, nullptr);
	}

	m_module = VK_NULL_HANDLE;
}
