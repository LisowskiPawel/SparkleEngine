// Hands the renderer's images to Streamline in the form it requires.

#pragma once

#include "FrameGraph/PassResourceDeclaration.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <sl.h>

#include <span>
#include <vector>

struct PassCommandContext;

struct StreamlineTextureBinding final
{
	FrameGraphTextureHandle Texture;
	sl::BufferType Tag = sl::kBufferTypeDepth;
	RenderViewportExtent Extent;

	bool IsOutput() const noexcept
	{
		const bool bOutput = Tag == sl::kBufferTypeScalingOutputColor;
		return bOutput;
	}
};

std::vector<PassResourceDeclaration> DescribeStreamlineTextureUsages(std::span<const StreamlineTextureBinding> textures);

// The tags of one evaluation. They point into one another, so they stay where they were made until it is recorded.
class StreamlineFrameResources final
{
public:
	StreamlineFrameResources(PassCommandContext& context, std::span<const StreamlineTextureBinding> textures);

	StreamlineFrameResources(const StreamlineFrameResources&) = delete;
	StreamlineFrameResources& operator=(const StreamlineFrameResources&) = delete;

	sl::Result TagForFrame(const sl::FrameToken& token, sl::ViewportHandle viewport, sl::CommandBuffer* commandBuffer) const noexcept;

private:
	std::vector<sl::Resource> m_resources;
	std::vector<sl::SubresourceRange> m_ranges;
	std::vector<sl::ResourceTag> m_tags;
};
