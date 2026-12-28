// The scene-wide lighting values the shaders read.

#pragma once

#include <cstdint>

struct SceneLightingUniformData
{
	std::uint32_t DirectionalLightCount = 0;
	std::uint32_t PointLightCount = 0;
	std::uint32_t SpotLightCount = 0;
	std::uint32_t RectLightCount = 0;
};

static_assert(sizeof(SceneLightingUniformData) == 16, "Scene lighting constants must occupy one shader constant register");
