// Hands the renderer's images to Streamline in the form it requires.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <array>
#include <span>
#include <sl.h>

class PassResourceBuilder;
struct PassCommandContext;

struct StreamlineTextureBinding final
{
	FrameGraphTextureHandle Texture;
	sl::BufferType Tag;
	RenderViewportExtent Extent;
	const char* Name;

	bool IsOutput() const noexcept { return Tag == sl::kBufferTypeScalingOutputColor; }
};

void DeclareStreamlineTextures(PassResourceBuilder& builder, std::span<const StreamlineTextureBinding> textures) noexcept;

class StreamlineFrameResources final
{
public:
	StreamlineFrameResources() noexcept = default;
	StreamlineFrameResources(const StreamlineFrameResources&) = delete;
	StreamlineFrameResources& operator=(const StreamlineFrameResources&) = delete;

	bool Resolve(PassCommandContext& context, const char* reason, std::span<const StreamlineTextureBinding> textures) noexcept;
	sl::Result TagForFrame(const sl::FrameToken& token, sl::ViewportHandle viewport) const noexcept;

	NativeGraphicsCommandListHandle GetCommandList() const noexcept { return m_commandList; }

private:
	// Ray Reconstruction has the largest set of textures. Keep SDK tag pointers
	// stable through evaluation without allocating during command recording.
	static constexpr std::size_t MaximumTextureCount = 10;

	std::array<sl::Resource, MaximumTextureCount> m_resources;
	std::array<sl::SubresourceRange, MaximumTextureCount> m_ranges;
	std::array<sl::ResourceTag, MaximumTextureCount> m_tags;
	NativeGraphicsCommandListHandle m_commandList = {};
	std::uint32_t m_textureCount = 0;
};
