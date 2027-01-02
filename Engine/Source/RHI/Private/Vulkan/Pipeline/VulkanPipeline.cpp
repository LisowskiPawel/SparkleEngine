// Creates Vulkan graphics and compute pipelines from their neutral descriptions.

#include "Vulkan/Pipeline/VulkanPipeline.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Validation/RhiValidation.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Pipeline/VulkanShaderModule.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <array>
#include <format>
#include <span>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanPipelineLogger, "RHI.Vulkan.Pipeline");

static constexpr VkColorComponentFlags AllColorChannels = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

// Command lists set the viewport and the scissor rectangle, so a pipeline fits every render size.
static constexpr VkPipelineViewportStateCreateInfo CommandListViewports{.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1};
static constexpr std::array CommandListStates{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
static constexpr VkPipelineDynamicStateCreateInfo CommandListDynamicState{
	.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
	.dynamicStateCount = static_cast<std::uint32_t>(CommandListStates.size()),
	.pDynamicStates = CommandListStates.data()};

static std::string ToDebugName(const wchar_t* debugName)
{
	const auto resolvedDebugName = debugName != nullptr ? Strings::ToNarrow(debugName) : std::string{"VulkanPipeline"};
	return resolvedDebugName;
}

static void RequirePipeline(VkResult result, std::string_view operation, const wchar_t* debugName)
{
	const bool bCreationFailed = !VulkanResult::Succeeded(result);
	if (bCreationFailed)
	{
		const std::string pipelineName = ToDebugName(debugName);
		const std::string nativeFailure = VulkanResult::FormatFailure(operation, result);
		const auto failureMessage = std::format("Failed to create Vulkan pipeline '{}': {}", pipelineName, nativeFailure);
		Diagnostics::Fatal(g_vulkanPipelineLogger, __FILE__, __LINE__, failureMessage);
	}
}

static VkFrontFace ToVkFrontFace(RhiFrontFaceWinding winding) noexcept
{
	switch (winding)
	{
		case RhiFrontFaceWinding::Clockwise:
			return VK_FRONT_FACE_CLOCKWISE;
		case RhiFrontFaceWinding::CounterClockwise:
			return VK_FRONT_FACE_COUNTER_CLOCKWISE;
	}

	Diagnostics::Fatal(g_vulkanPipelineLogger, __FILE__, __LINE__, "Vulkan received an unsupported front-face winding.");
}

static VkPolygonMode ToVkPolygonMode(RhiFillMode fillMode) noexcept
{
	switch (fillMode)
	{
		case RhiFillMode::Solid:
			return VK_POLYGON_MODE_FILL;
		case RhiFillMode::Wireframe:
			return VK_POLYGON_MODE_LINE;
	}

	Diagnostics::Fatal(g_vulkanPipelineLogger, __FILE__, __LINE__, "Vulkan received an unsupported fill mode.");
}

static VkFormat ToVkVertexFormat(RhiVertexElementFormat format) noexcept
{
	switch (format)
	{
		case RhiVertexElementFormat::Float2:
			return VK_FORMAT_R32G32_SFLOAT;
		case RhiVertexElementFormat::Float4:
			return VK_FORMAT_R32G32B32A32_SFLOAT;
		case RhiVertexElementFormat::Float3:
			return VK_FORMAT_R32G32B32_SFLOAT;
	}

	Diagnostics::Fatal(g_vulkanPipelineLogger, __FILE__, __LINE__, "Vulkan received an unsupported vertex element format.");
}

static std::vector<VkVertexInputBindingDescription> BuildVertexBindings(const RhiVertexInputDeclaration& input)
{
	std::vector<VkVertexInputBindingDescription> bindings;
	for (const RhiVertexInputBinding& binding : std::span(input.Bindings).first(input.BindingCount))
	{
		bindings.push_back({.binding = binding.Binding, .stride = binding.StrideInBytes, .inputRate = VK_VERTEX_INPUT_RATE_VERTEX});
	}

	return bindings;
}

static std::vector<VkVertexInputAttributeDescription> BuildVertexAttributes(const RhiVertexInputDeclaration& input)
{
	std::vector<VkVertexInputAttributeDescription> attributes;
	for (const RhiVertexInputElement& element : std::span(input.Elements).first(input.ElementCount))
	{
		attributes.push_back({.location = element.Location, .binding = element.Binding, .format = ToVkVertexFormat(element.Format), .offset = element.OffsetInBytes});
	}

	return attributes;
}

static std::vector<VkFormat> BuildColorFormats(const RhiGraphicsPipelineDesc& desc)
{
	std::vector<VkFormat> formats;
	for (const PixelFormat format : std::span(desc.ColorAttachmentFormats).first(desc.ColorAttachmentCount))
	{
		const auto nativeFormat = VulkanTypeConversions::ToVkFormat(format);
		formats.push_back(nativeFormat);
	}

	return formats;
}

static VkPipelineRasterizationStateCreateInfo BuildRasterizationState(const RhiRasterizerState& rasterizer)
{
	VkPipelineRasterizationStateCreateInfo rasterizationState = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = rasterizer.bDepthClipEnable ? VK_FALSE : VK_TRUE,
		.polygonMode = ToVkPolygonMode(rasterizer.FillMode),
		.cullMode = VulkanTypeConversions::ToVkCullModeFlags(rasterizer.CullMode),
		.frontFace = ToVkFrontFace(rasterizer.FrontFaceWinding),
		.lineWidth = 1.0f};
	return rasterizationState;
}

static VkPipelineColorBlendAttachmentState BuildBlendAttachment(RhiBlendMode blend)
{
	VkPipelineColorBlendAttachmentState state{.colorWriteMask = AllColorChannels};
	const bool bIsAddOverTransmitted = blend == RhiBlendMode::AddOverTransmitted;
	if (bIsAddOverTransmitted)
	{
		state.blendEnable = VK_TRUE;
		state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
		state.dstColorBlendFactor = VK_BLEND_FACTOR_SRC1_COLOR;
		state.colorBlendOp = VK_BLEND_OP_ADD;
		state.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		state.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		state.alphaBlendOp = VK_BLEND_OP_ADD;
	}

	return state;
}

static VkPipelineDepthStencilStateCreateInfo BuildDepthStencilState(const RhiGraphicsPipelineDesc& desc)
{
	const bool bHasAttachment = desc.DepthStencilAttachmentFormat != PixelFormat::Unknown;
	VkPipelineDepthStencilStateCreateInfo depthStencilState = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		.depthTestEnable = bHasAttachment && desc.Depth.bDepthEnable ? VK_TRUE : VK_FALSE,
		.depthWriteEnable = bHasAttachment && desc.Depth.bDepthWriteEnable ? VK_TRUE : VK_FALSE,
		.depthCompareOp = VulkanTypeConversions::ToVkCompareOp(desc.Depth.DepthFunc),
		.maxDepthBounds = 1.0f};
	return depthStencilState;
}

VulkanPipeline::VulkanPipeline(VulkanDevice& device, const RhiGraphicsPipelineDesc& desc) :
	m_device(device.GetNativeDevice()),
	m_bindPoint(VK_PIPELINE_BIND_POINT_GRAPHICS)
{
	RhiValidation::ValidateGraphicsPipelineDesc(desc);
	const bool bNeedsDualSourceBlend = desc.Blend == RhiBlendMode::AddOverTransmitted;
	const bool bUnsupportedBlend = bNeedsDualSourceBlend && !device.GetFeatureStatus().bSupportsDualSourceBlending;
	if (bUnsupportedBlend)
	{
		throw Diagnostics::Error("Rasterized transparency requires Vulkan dualSrcBlend. Use the ray-traced G-buffer for this device.");
	}

	const std::string debugName = ToDebugName(desc.DebugName);
	m_pipelineLayout.emplace(device, desc.BindingLayout, debugName);

	VulkanShaderModule vertexShader(device, desc.VertexShader, debugName);
	VulkanShaderModule pixelShader(device, desc.PixelShader, debugName);

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages;
	const auto stageInfo = vertexShader.BuildStageCreateInfo();
	shaderStages.push_back(stageInfo);

	const bool bHasPixelShader = static_cast<bool>(pixelShader);
	if (bHasPixelShader)
	{
		const auto stageInfo = pixelShader.BuildStageCreateInfo();
		shaderStages.push_back(stageInfo);
	}

	m_pipeline = CreateGraphicsPipeline(desc, shaderStages);
	device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, m_pipeline, debugName);
}

VkPipeline VulkanPipeline::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc, std::span<const VkPipelineShaderStageCreateInfo> shaderStages) const
{
	const std::vector<VkVertexInputBindingDescription> vertexBindings = BuildVertexBindings(desc.VertexInput);
	const std::vector<VkVertexInputAttributeDescription> vertexAttributes = BuildVertexAttributes(desc.VertexInput);

	const VkPipelineVertexInputStateCreateInfo vertexInput{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = static_cast<std::uint32_t>(vertexBindings.size()),
		.pVertexBindingDescriptions = vertexBindings.data(),
		.vertexAttributeDescriptionCount = static_cast<std::uint32_t>(vertexAttributes.size()),
		.pVertexAttributeDescriptions = vertexAttributes.data()};

	const VkPipelineInputAssemblyStateCreateInfo inputAssembly{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VulkanTypeConversions::ToVkPrimitiveTopology(desc.PrimitiveTopology)};
	const VkPipelineRasterizationStateCreateInfo rasterization = BuildRasterizationState(desc.Rasterizer);
	const VkPipelineMultisampleStateCreateInfo multisample{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = static_cast<VkSampleCountFlagBits>(desc.SampleCount)};
	const VkPipelineDepthStencilStateCreateInfo depthStencil = BuildDepthStencilState(desc);
	const std::vector<VkPipelineColorBlendAttachmentState> blendAttachments(desc.ColorAttachmentCount, BuildBlendAttachment(desc.Blend));

	const VkPipelineColorBlendStateCreateInfo colorBlend{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.attachmentCount = desc.ColorAttachmentCount,
		.pAttachments = blendAttachments.data()};

	const std::vector<VkFormat> colorFormats = BuildColorFormats(desc);

	const VkPipelineRenderingCreateInfo rendering{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = desc.ColorAttachmentCount,
		.pColorAttachmentFormats = colorFormats.data(),
		.depthAttachmentFormat = VulkanTypeConversions::ToVkFormat(desc.DepthStencilAttachmentFormat)};

	const VkGraphicsPipelineCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &rendering,
		.stageCount = static_cast<std::uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),
		.pVertexInputState = &vertexInput,
		.pInputAssemblyState = &inputAssembly,
		.pViewportState = &CommandListViewports,
		.pRasterizationState = &rasterization,
		.pMultisampleState = &multisample,
		.pDepthStencilState = &depthStencil,
		.pColorBlendState = &colorBlend,
		.pDynamicState = &CommandListDynamicState,
		.layout = GetPipelineLayout()};

	VkPipeline pipeline = VK_NULL_HANDLE;
	const VkResult result = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &createInfo, nullptr, &pipeline);
	RequirePipeline(result, "vkCreateGraphicsPipelines", desc.DebugName);
	return pipeline;
}

VulkanPipeline::VulkanPipeline(VulkanDevice& device, const RhiComputePipelineDesc& desc) :
	m_device(device.GetNativeDevice()),
	m_bindPoint(VK_PIPELINE_BIND_POINT_COMPUTE)
{
	RhiValidation::ValidateComputePipelineDesc(desc);
	const std::string debugName = ToDebugName(desc.DebugName);
	m_pipelineLayout.emplace(device, desc.BindingLayout, debugName);

	VulkanShaderModule computeShader(device, desc.ComputeShader, debugName);
	const VkComputePipelineCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = computeShader.BuildStageCreateInfo(), .layout = GetPipelineLayout()};

	const VkResult result = vkCreateComputePipelines(m_device, VK_NULL_HANDLE, 1, &createInfo, nullptr, &m_pipeline);
	RequirePipeline(result, "vkCreateComputePipelines", desc.DebugName);
	device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, m_pipeline, debugName);
}

VulkanPipeline::~VulkanPipeline() noexcept
{
	vkDestroyPipeline(m_device, m_pipeline, nullptr);
}

VkPipelineLayout VulkanPipeline::GetPipelineLayout() const noexcept
{
	auto pipelineLayout = m_pipelineLayout->Get();
	return pipelineLayout;
}
