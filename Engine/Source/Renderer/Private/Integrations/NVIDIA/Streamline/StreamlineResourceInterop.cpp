// Hands the renderer's images to Streamline in the form it requires.

#include "PCH.h"
#include "Integrations/NVIDIA/Streamline/StreamlineResourceInterop.h"

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "RHI/Public/Commands/RhiCommandList.h"

// Vulkan has no queries for an image's properties, so the SDK takes them from the caller.
static void DescribeVulkanImage(sl::Resource& resource, sl::SubresourceRange& range, const NativeTextureViewInfo& view) noexcept
{
	resource.view = view.View.Value;
	resource.width = view.Width;
	resource.height = view.Height;
	resource.nativeFormat = view.NativeFormat;
	resource.mipLevels = view.MipLevels;
	resource.arrayLayers = view.ArrayLayers;
	resource.flags = view.NativeFlags;
	resource.usage = view.NativeUsage;
	range.aspectMask = view.SubresourceAspectMask;
	range.baseMipLevel = view.SubresourceBaseMipLevel;
	range.levelCount = view.SubresourceLevelCount;
	range.baseArrayLayer = view.SubresourceBaseArrayLayer;
	range.layerCount = view.SubresourceLayerCount;
	resource.next = &range;
}

std::vector<PassResourceDeclaration> DescribeStreamlineTextureUsages(std::span<const StreamlineTextureBinding> textures)
{
	std::vector<PassResourceDeclaration> declarations;
	for (const StreamlineTextureBinding& texture : textures)
	{
		const ResourceUsage usage = texture.IsOutput() ? ResourceUsage::UnorderedAccess : ResourceUsage::ShaderRead;
		declarations.push_back({texture.Texture, usage});
	}

	return declarations;
}

StreamlineFrameResources::StreamlineFrameResources(PassCommandContext& context, std::span<const StreamlineTextureBinding> textures) :
	m_resources(textures.size()),
	m_ranges(textures.size()),
	m_tags(textures.size())
{
	const bool bVulkan = context.CommandList.GetBackendApi() == RhiBackendApi::Vulkan;
	for (std::size_t index = 0; index < textures.size(); ++index)
	{
		const StreamlineTextureBinding& texture = textures[index];
		const RhiResourceState state = texture.IsOutput() ? RhiResourceState::UnorderedAccess : RhiResourceState::ShaderResource;
		const NativeTextureViewInfo view = context.Resources.ResolveNativeTextureView(texture.Texture, state);
		m_resources[index] = sl::Resource{sl::ResourceType::eTex2d, view.Resource.Value, view.NativeState};
		if (bVulkan)
		{
			DescribeVulkanImage(m_resources[index], m_ranges[index], view);
		}

		const sl::Extent extent{.top = 0, .left = 0, .width = texture.Extent.Width, .height = texture.Extent.Height};
		m_tags[index] = sl::ResourceTag{&m_resources[index], texture.Tag, sl::ResourceLifecycle::eValidUntilEvaluate, &extent};
	}
}

sl::Result StreamlineFrameResources::TagForFrame(const sl::FrameToken& token, sl::ViewportHandle viewport, sl::CommandBuffer* commandBuffer) const noexcept
{
	auto* const tagsData = m_tags.data();
	auto tagForFrame = slSetTagForFrame(token, viewport, tagsData, static_cast<std::uint32_t>(m_tags.size()), commandBuffer);
	return tagForFrame;
}
