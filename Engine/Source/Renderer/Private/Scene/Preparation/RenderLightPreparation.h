#pragma once

#include "ShaderData/LightGpuData.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"

#include <variant>
#include <span>

struct PreparedRenderScene;

struct PreparedRenderLight final
{
	RenderObjectId Object;
	std::variant<std::monostate, DirectionalLightGpuData, PointLightGpuData, SpotLightGpuData, RectLightGpuData> Payload;
};

void PrepareRenderLights(std::span<const RenderLightData> inputs, std::span<PreparedRenderLight> outputs) noexcept;
void CommitPreparedRenderLights(std::span<const PreparedRenderLight> lights, PreparedRenderScene& preparedScene);
