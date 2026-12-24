#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"

#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <array>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRenderCommandListLogger, "RHI.Vulkan.CommandList");

void VulkanRenderCommandList::BindVertexBuffer(const RhiVertexBufferView& view) noexcept
{
	TrackResource(view.Resource);
	const VkBuffer buffer = ResolveVertexInputBuffer(view.Resource);
	constexpr VkDeviceSize offset = 0;
	vkCmdBindVertexBuffers(m_commandBuffer, 0, 1, &buffer, &offset);
}

void VulkanRenderCommandList::BindIndexBuffer(const RhiIndexBufferView& view) noexcept
{
	TrackResource(view.Resource);
	const VkBuffer buffer = ResolveVertexInputBuffer(view.Resource);
	vkCmdBindIndexBuffer(m_commandBuffer, buffer, 0, VulkanTypeConversions::ToVkIndexType(view.Format));
}

static VkClearColorValue ToNativeClearColor(PixelFormat format, RhiClearColorView color) noexcept
{
	VkClearColorValue clear{};
	if (format == PixelFormat::R32_UInt)
	{
		std::ranges::transform(color, clear.uint32, [](float value) { return static_cast<std::uint32_t>(value); });
	}
	else
	{
		std::ranges::copy(color, clear.float32);
	}
	return clear;
}

void VulkanRenderCommandList::BeginRasterPass(std::span<const RhiRasterColorAttachment> colors, const RhiRasterDepthStencilAttachment& depthStencil) noexcept
{
	EndDynamicRenderingIfNeeded();
	if (colors.size() > MaxRenderTargets)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan raster pass exceeds the color attachment limit.");
	}
	if (m_scissorRect.extent.width == 0 || m_scissorRect.extent.height == 0)
	{
		return;
	}

	std::array<VkRenderingAttachmentInfo, MaxRenderTargets> attachments{};
	for (std::size_t index = 0; index < colors.size(); ++index)
	{
		const auto& color = colors[index];
		attachments[index] = {
		    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		    .imageView = VulkanDescriptorHandles::DecodeImageViewCpuHandle(color.View),
		    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		    .loadOp = color.Clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
		    .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		    .clearValue = {.color = color.Clear ? ToNativeClearColor(color.Format, *color.Clear) : VkClearColorValue{}}};
	}

	const VkRenderingAttachmentInfo depthAttachment{
	    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
	    .imageView = VulkanDescriptorHandles::DecodeImageViewCpuHandle(depthStencil.View),
	    .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
	    .loadOp = depthStencil.ClearDepth ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
	    .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
	    .clearValue = {.depthStencil = {.depth = depthStencil.ClearDepth.value_or(0.0f)}}};
	const bool bStencil = depthStencil.View && PixelFormatHasStencilAspect(depthStencil.Format);
	const VkRenderingInfo renderingInfo{
	    .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
	    .renderArea = m_scissorRect,
	    .layerCount = 1u,
	    .colorAttachmentCount = static_cast<std::uint32_t>(colors.size()),
	    .pColorAttachments = attachments.data(),
	    .pDepthAttachment = depthStencil.View ? &depthAttachment : nullptr,
	    .pStencilAttachment = bStencil ? &depthAttachment : nullptr};
	vkCmdBeginRendering(m_commandBuffer, &renderingInfo);
	m_bDynamicRenderingActive = true;
}

void VulkanRenderCommandList::EndRasterPass() noexcept
{
	EndDynamicRenderingIfNeeded();
}

void VulkanRenderCommandList::SetViewport(const RhiViewport& viewport) noexcept
{
	const VkViewport
	    nativeViewport{.x = viewport.X, .y = viewport.Y + viewport.Height, .width = viewport.Width, .height = -viewport.Height, .minDepth = viewport.MinDepth, .maxDepth = viewport.MaxDepth};

	vkCmdSetViewport(m_commandBuffer, 0, 1, &nativeViewport);
}

void VulkanRenderCommandList::SetScissorRect(const RhiRect& rect) noexcept
{
	const VkRect2D nativeRect{
	    .offset = VkOffset2D{.x = rect.Left, .y = rect.Top},
	    .extent = VkExtent2D{.width = static_cast<std::uint32_t>(rect.Right - rect.Left), .height = static_cast<std::uint32_t>(rect.Bottom - rect.Top)}};

	m_scissorRect = nativeRect;
	vkCmdSetScissor(m_commandBuffer, 0, 1, &nativeRect);
}

void VulkanRenderCommandList::DrawIndexedInstanced(
    std::uint32_t indexCountPerInstance,
    std::uint32_t instanceCount,
    std::uint32_t startIndexLocation,
    std::int32_t baseVertexLocation,
    std::uint32_t startInstanceLocation) noexcept
{
	if (!m_bDynamicRenderingActive)
	{
		return;
	}

	FlushGraphicsDescriptorSets();
	vkCmdDrawIndexed(m_commandBuffer, indexCountPerInstance, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
}

void VulkanRenderCommandList::DrawInstanced(std::uint32_t vertexCountPerInstance, std::uint32_t instanceCount, std::uint32_t startVertexLocation, std::uint32_t startInstanceLocation) noexcept
{
	if (!m_bDynamicRenderingActive)
	{
		return;
	}

	FlushGraphicsDescriptorSets();
	vkCmdDraw(m_commandBuffer, vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
}

void VulkanRenderCommandList::Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept
{
	EndDynamicRenderingIfNeeded();
	FlushComputeDescriptorSets();
	vkCmdDispatch(m_commandBuffer, groupCountX, groupCountY, groupCountZ);
}

void VulkanRenderCommandList::EndDynamicRenderingIfNeeded() noexcept
{
	if (m_bDynamicRenderingActive)
	{
		vkCmdEndRendering(m_commandBuffer);
		m_bDynamicRenderingActive = false;
	}
}
