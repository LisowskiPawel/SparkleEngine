#include "Temporal/TemporalJitter.h"

static float RadicalInverse(std::uint32_t index, std::uint32_t base) noexcept
{
	float result = 0.0f;
	float fraction = 1.0f;
	while (index != 0u)
	{
		fraction /= static_cast<float>(base);
		result += static_cast<float>(index % base) * fraction;
		index /= base;
	}
	return result;
}

DirectX::XMFLOAT2 GenerateHaltonJitterNdc(RenderViewportExtent extent, std::uint64_t frameId) noexcept
{
	if (extent.Width <= 1u || extent.Height <= 1u)
	{
		return {};
	}

	constexpr std::uint32_t phaseCount = 16u;
	const auto sample = static_cast<std::uint32_t>(frameId % phaseCount) + 1u;
	const float x = RadicalInverse(sample, 2u) - 0.5f;
	const float y = RadicalInverse(sample, 3u) - 0.5f;
	return {2.0f * x / static_cast<float>(extent.Width), -(2.0f * y / static_cast<float>(extent.Height))};
}
