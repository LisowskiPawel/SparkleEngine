// Turns the scene's lights into the rows the lighting shaders read.

#pragma once

#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "ShaderData/LightGpuData.h"

#include <span>
#include <vector>

// The object order matches the four light tables. Only CPU preparation and history validation read these rows.
struct RenderLightRows final
{
	std::vector<DirectionalLightGpuData> Directional;
	std::vector<PointLightGpuData> Point;
	std::vector<SpotLightGpuData> Spot;
	std::vector<RectLightGpuData> Rect;
	std::vector<RenderObjectId> Objects;
};

// Leaves out a light that is hidden or whose kind is switched off.
void GatherLights(std::span<const RenderLightData> lights, RenderLightRows& rows);
