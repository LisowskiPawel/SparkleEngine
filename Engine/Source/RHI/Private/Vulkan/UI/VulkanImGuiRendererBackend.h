// Runs ImGui's own Vulkan renderer on the engine's device and descriptors.

#pragma once

#include "RHI/Public/UI/ImGuiRendererBackend.h"
#include "Vulkan/VulkanIncludes.h"

#include <vector>

class VulkanDescriptorAllocator;
class VulkanDevice;
class SwapChain;

class VulkanImGuiRendererBackend final : public ImGuiRendererBackend
{
public:
	VulkanImGuiRendererBackend(VulkanDevice& device, const SwapChain& swapChain, VulkanDescriptorAllocator& descriptorAllocator) noexcept;

private:
	bool InitializeNative() override;
	void BeginNativeFrame() noexcept override;
	std::uint64_t ResolveNativeTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept override;
	void UpdateNativeTexture(ImTextureData& texture) noexcept override;
	void RenderNativeDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept override;
	void ShutdownNative() noexcept override;
	void ReleaseFrameTextureSets() noexcept;

	VulkanDevice& m_device;
	const SwapChain& m_swapChain;
	VulkanDescriptorAllocator& m_descriptorAllocator;

	// ImGui draws an image through a descriptor set, which lives until the GPU has finished the frame that asked for it.
	std::vector<std::vector<VkDescriptorSet>> m_frameTextureSets;
	std::size_t m_frameSlot = 0;
};
