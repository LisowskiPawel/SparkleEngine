#include "Streamline/StreamlineResourceInterop.h"

#include "Commands/RenderCommandContext.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "FrameGraph/Builder/PassResourceBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "RHI/Public/Interop/RhiInteropService.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineInteropLogger, "Renderer.Streamline.ResourceInterop");

static void SetStreamlineResource(sl::Resource& resource, sl::SubresourceRange& range, ERhiBackendApi backendApi, const NativeTextureViewInfo& view) noexcept
{
	resource = sl::Resource{sl::ResourceType::eTex2d, view.Resource.Value, view.NativeState};
	if (backendApi == ERhiBackendApi::Vulkan)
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
}

void DeclareStreamlineTextures(PassResourceBuilder& builder, std::span<const StreamlineTextureBinding> textures) noexcept
{
	for (const StreamlineTextureBinding& texture : textures)
	{
		const ResourceUsage usage = texture.IsOutput() ? ResourceUsage::UnorderedAccess : ResourceUsage::ShaderRead;
		builder.DeclareUsage(texture.Texture.GetResourceHandle(), usage, texture.Name);
	}
}

bool StreamlineFrameResources::Resolve(PassCommandContext& context, const char* reason, std::span<const StreamlineTextureBinding> textures) noexcept
{
	m_textureCount = 0;
	if (textures.size() > m_tags.size())
	{
		SPDLOG_LOGGER_ERROR(g_streamlineInteropLogger, "{} needs {} resource tags, but the frame can carry {}.", reason, textures.size(), m_tags.size());
		return false;
	}

	RenderCommandList& commandList = context.Commands.GetRenderCommandList();
	const RhiNativeInteropRequest request{.Consumer = ERhiNativeInteropConsumer::ExternalProvider, .Reason = reason};
	const ERhiBackendApi backendApi = commandList.GetBackendApi();
	m_commandList = commandList.GetNativeHandle(request);
	if (!m_commandList)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineInteropLogger, "{} could not obtain a native command list.", reason);
		return false;
	}

	for (std::size_t index = 0; index < textures.size(); ++index)
	{
		const StreamlineTextureBinding& texture = textures[index];
		const ResourceState state = texture.IsOutput() ? ResourceState::UnorderedAccess : ResourceState::ShaderResource;
		const NativeTextureViewInfo view = context.Resources.ResolveNativeTextureView(texture.Texture, state, request);
		const bool bValidView = backendApi == ERhiBackendApi::Vulkan ? static_cast<bool>(view) : static_cast<bool>(view.Resource);
		if (!bValidView)
		{
			SPDLOG_LOGGER_ERROR(g_streamlineInteropLogger, "{} could not resolve the native texture for {}.", reason, texture.Name);
			return false;
		}

		SetStreamlineResource(m_resources[index], m_ranges[index], backendApi, view);
		const sl::Extent extent{.top = 0, .left = 0, .width = texture.Extent.Width, .height = texture.Extent.Height};
		m_tags[index] = sl::ResourceTag{&m_resources[index], texture.Tag, sl::ResourceLifecycle::eValidUntilEvaluate, &extent};
	}

	m_textureCount = static_cast<std::uint32_t>(textures.size());
	return true;
}

sl::Result StreamlineFrameResources::TagForFrame(const sl::FrameToken& token, sl::ViewportHandle viewport) const noexcept
{
	auto* commandBuffer = static_cast<sl::CommandBuffer*>(m_commandList.Value);
	return slSetTagForFrame(token, viewport, m_tags.data(), m_textureCount, commandBuffer);
}
