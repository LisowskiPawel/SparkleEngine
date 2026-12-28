// Names a resource within one frame's graph.

#pragma once

#include <cstdint>
#include <limits>

struct FrameGraphResourceHandle
{
	static constexpr std::uint32_t INVALID_INDEX = (std::numeric_limits<std::uint32_t>::max)();

	std::uint32_t Index = INVALID_INDEX;

	constexpr bool IsValid() const noexcept
	{
		const bool bValid = Index != INVALID_INDEX;
		return bValid;
	}
};

// Typed handles keep pass declarations from binding one resource kind as another.
struct FrameGraphTextureHandle final : FrameGraphResourceHandle
{
};

struct FrameGraphBufferHandle final : FrameGraphResourceHandle
{
};

struct FrameGraphAccelerationStructureHandle final : FrameGraphResourceHandle
{
};
