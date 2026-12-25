// Runs a Streamline feature for one frame of one viewport.

#pragma once

#include <cstdint>

#include <sl.h>

class StreamlineFrameResources;
struct ImageProviderFrameInput;

class StreamlineFrameEvaluation final
{
public:
	StreamlineFrameEvaluation(sl::ViewportHandle viewport, const StreamlineFrameResources& resources) noexcept;

	bool AcquireFrameToken(std::uint64_t frameId) noexcept;
	bool Evaluate(sl::Feature feature, const ImageProviderFrameInput& frameInput) noexcept;

private:
	sl::Result SetViewConstants(const ImageProviderFrameInput& frameInput) const noexcept;

	const StreamlineFrameResources& m_resources;
	sl::ViewportHandle m_viewport;
	sl::CommandBuffer* m_commandBuffer;
	sl::FrameToken* m_frameToken = nullptr;
};
