#pragma once

#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

struct RenderObjectDynamicData final
{
	RenderObjectId Object;
	DirectX::XMFLOAT4X4 WorldMatrix{};
	bool bVisible = true;
};

struct RenderLightData final
{
	RenderObjectId Object;
	SceneLightDesc Description;
};

struct RenderSceneDynamicData final
{
	std::vector<RenderObjectDynamicData> Objects;
	std::vector<RenderLightData> Lights;
	std::vector<DirectX::XMFLOAT4X4> JointMatrices;
};
