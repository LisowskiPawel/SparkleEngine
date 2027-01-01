// Runs ImGui's own Vulkan renderer on the engine's device and descriptors.

#include "Vulkan/UI/VulkanImGuiRendererBackend.h"

#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <backends/imgui_impl_vulkan.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanImGuiBackendLogger, "RHI.Vulkan.ImGui");

static void CheckResult(VkResult result)
{
	const bool bFailed = result != VK_SUCCESS;
	if (bFailed)
	{
		const std::string failureMessage = VulkanResult::FormatFailure("ImGui Vulkan backend", result);
		SPDLOG_LOGGER_ERROR(g_vulkanImGuiBackendLogger, "{}", failureMessage);
	}
}

VulkanImGuiRendererBackend::VulkanImGuiRendererBackend(VulkanDevice& device, const SwapChain& swapChain, VulkanDescriptorAllocator& descriptorAllocator) noexcept :
	m_device(device),
	m_swapChain(swapChain),
	m_descriptorAllocator(descriptorAllocator)
{
}

bool VulkanImGuiRendererBackend::InitializeNative()
{
	const VkFormat colorFormat = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat);
	ImGui_ImplVulkan_InitInfo initInfo = {};
	initInfo.ApiVersion = VK_API_VERSION_1_3;
	initInfo.Instance = m_device.GetInstance();
	initInfo.PhysicalDevice = m_device.GetPhysicalDevice();
	initInfo.Device = m_device.GetNativeDevice();
	initInfo.QueueFamily = m_device.GetQueueFamilyIndex(RhiQueueType::Graphics);
	initInfo.Queue = m_device.GetCommandQueue(RhiQueueType::Graphics).GetNativeQueue();
	initInfo.DescriptorPoolSize = 1024;
	initInfo.MinImageCount = m_swapChain.GetBackBufferCount();
	initInfo.ImageCount = m_swapChain.GetBackBufferCount();
	initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	initInfo.PipelineInfoMain.PipelineRenderingCreateInfo = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &colorFormat};
	initInfo.UseDynamicRendering = true;
	initInfo.CheckVkResultFn = &CheckResult;

	const auto maximumFramesInFlight = m_swapChain.GetMaximumFramesInFlight();
	m_frameTextureSets.resize(maximumFramesInFlight);
	const bool bInitializeNative = ImGui_ImplVulkan_Init(&initInfo);
	return bInitializeNative;
}

void VulkanImGuiRendererBackend::BeginNativeFrame() noexcept
{
	ImGui_ImplVulkan_NewFrame();
	m_frameSlot = (m_frameSlot + 1) % m_frameTextureSets.size();
	ReleaseFrameTextureSets();
}

std::uint64_t VulkanImGuiRendererBackend::ResolveNativeTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept
{
	const VkImageView imageView = m_descriptorAllocator.GetRegisteredImageView(shaderResourceView);
	const bool bMissingImageView = imageView == VK_NULL_HANDLE;
	if (bMissingImageView)
	{
		return 0;
	}

	const RhiSamplerDesc linearClamp{.Address = MakeRhiSamplerAddressModes(RhiSamplerAddressMode::Clamp)};
	const VkSampler sampler = m_device.GetImmutableSampler(linearClamp);
	const VkDescriptorSet descriptorSet = ImGui_ImplVulkan_AddTexture(sampler, imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	m_frameTextureSets[m_frameSlot].push_back(descriptorSet);

	const std::uint64_t nativeTextureId = reinterpret_cast<std::uint64_t>(descriptorSet);
	return nativeTextureId;
}

void VulkanImGuiRendererBackend::UpdateNativeTexture(ImTextureData& texture) noexcept
{
	ImGui_ImplVulkan_UpdateTexture(&texture);
}

void VulkanImGuiRendererBackend::RenderNativeDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept
{
	const VkCommandBuffer commandBuffer = static_cast<VulkanCommandList&>(commandList).GetVulkanCommandBuffer();
	ImGui_ImplVulkan_RenderDrawData(drawData, commandBuffer);
}

void VulkanImGuiRendererBackend::ShutdownNative() noexcept
{
	for (m_frameSlot = 0; m_frameSlot < m_frameTextureSets.size(); ++m_frameSlot)
	{
		ReleaseFrameTextureSets();
	}

	m_frameTextureSets.clear();
	ImGui_ImplVulkan_Shutdown();
}

void VulkanImGuiRendererBackend::ReleaseFrameTextureSets() noexcept
{
	for (const VkDescriptorSet descriptorSet : m_frameTextureSets[m_frameSlot])
	{
		ImGui_ImplVulkan_RemoveTexture(descriptorSet);
	}

	m_frameTextureSets[m_frameSlot].clear();
}
