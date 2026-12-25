#include "View/TemporalJitter.h"

#include <cmath>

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

DirectX::XMFLOAT2 GenerateHaltonJitterNdc(RenderViewportExtent renderExtent, RenderViewportExtent outputExtent, std::uint64_t frameId) noexcept
{
	if (renderExtent.Width <= 1u || renderExtent.Height <= 1u)
	{
		return {};
	}

	// DLSS expects eight jitter phases for every output pixel a render pixel covers.
	const float upscaleRatio = static_cast<float>(outputExtent.Width) / static_cast<float>(renderExtent.Width);
	const auto phaseCount = static_cast<std::uint32_t>(std::ceil(8.0f * upscaleRatio * upscaleRatio));
	const auto sample = static_cast<std::uint32_t>(frameId % phaseCount) + 1u;
	const float x = RadicalInverse(sample, 2u) - 0.5f;
	const float y = RadicalInverse(sample, 3u) - 0.5f;
	return {2.0f * x / static_cast<float>(renderExtent.Width), -(2.0f * y / static_cast<float>(renderExtent.Height))};
}
