// How many lights of each kind the scene holds.

#pragma once

struct SceneLightingUniformData
{
	uint DirectionalLightCount;
	uint PointLightCount;
	uint SpotLightCount;
	uint RectLightCount;
};

ConstantBuffer<SceneLightingUniformData> SceneLighting;
