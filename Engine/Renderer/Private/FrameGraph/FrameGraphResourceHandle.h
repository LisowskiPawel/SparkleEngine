#pragma once

#include <cstdint>
#include <limits>

struct FrameGraphResourceHandle
{
	static constexpr std::uint32_t INVALID_INDEX = (std::numeric_limits<std::uint32_t>::max)();

	std::uint32_t index = INVALID_INDEX;

	constexpr bool IsValid() const noexcept { return index != INVALID_INDEX; }

	constexpr bool operator==(const FrameGraphResourceHandle&) const noexcept = default;
};

// Typed handles keep pass declarations from binding one resource kind as another.
struct FrameGraphTextureHandle final : FrameGraphResourceHandle
{
	constexpr bool operator==(const FrameGraphTextureHandle&) const noexcept = default;
};

struct FrameGraphBufferHandle final : FrameGraphResourceHandle
{
	constexpr bool operator==(const FrameGraphBufferHandle&) const noexcept = default;
};

struct FrameGraphAccelerationStructureHandle final : FrameGraphResourceHandle
{
	constexpr bool operator==(const FrameGraphAccelerationStructureHandle&) const noexcept = default;
};
