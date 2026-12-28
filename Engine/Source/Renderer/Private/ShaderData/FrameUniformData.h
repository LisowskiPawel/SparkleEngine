// The per-frame values every shader can read, laid out as the shaders expect.

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

struct alignas(256) FrameUniformData
{
	std::uint32_t FrameIndex = 0u;
	float DeltaTimeSeconds = 0.0f;
};

static_assert(offsetof(FrameUniformData, DeltaTimeSeconds) == 4u);

inline FrameUniformData BuildFrameUniformData(std::uint64_t frameId, std::chrono::duration<double> unscaledDelta) noexcept
{
	FrameUniformData frameUniformData = {.FrameIndex = static_cast<std::uint32_t>(frameId), .DeltaTimeSeconds = static_cast<float>(unscaledDelta.count())};
	return frameUniformData;
}
