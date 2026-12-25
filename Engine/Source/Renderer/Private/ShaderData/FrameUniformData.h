// The per-frame values every shader can read, laid out as the shaders expect.

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <type_traits>

struct alignas(256) FrameUniformData
{
	std::uint32_t FrameIndex = 0u;
	float DeltaTimeSeconds = 0.0f;
};

static_assert(std::is_standard_layout_v<FrameUniformData>);
static_assert(std::is_trivially_copyable_v<FrameUniformData>);
static_assert(alignof(FrameUniformData) >= 256);
static_assert(sizeof(FrameUniformData) % 256 == 0);
static_assert(sizeof(FrameUniformData) <= 64 * 1024);
static_assert(offsetof(FrameUniformData, FrameIndex) == 0u);
static_assert(offsetof(FrameUniformData, DeltaTimeSeconds) == 4u);

FrameUniformData BuildFrameUniformData(std::uint64_t frameId, std::chrono::duration<double> unscaledDelta) noexcept;
