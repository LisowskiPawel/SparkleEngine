#include "PCH.h"

#include "ShaderData/FrameUniformData.h"

FrameUniformData BuildFrameUniformData(std::uint64_t frameId, std::chrono::duration<double> unscaledDelta) noexcept
{
	return FrameUniformData{.FrameIndex = static_cast<std::uint32_t>(frameId), .DeltaTimeSeconds = static_cast<float>(unscaledDelta.count())};
}
