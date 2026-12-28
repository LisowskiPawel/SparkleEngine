// Converts the photometric units and colour temperature a light is authored with to the quantities light is computed from.

#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

// Luminous intensity in candela, along the light's axis, that one unit of its intensity stands for.
SPARKLE_ASSETS_API float GetCandelaPerUnit(const PointLightDesc& light) noexcept;
SPARKLE_ASSETS_API float GetCandelaPerUnit(const SpotLightDesc& light) noexcept;
SPARKLE_ASSETS_API float GetCandelaPerUnit(const RectLightDesc& light) noexcept;

// The light's colour under its temperature, in linear Rec. 709.
SPARKLE_ASSETS_API DirectX::XMFLOAT3 GetEmittedColor(const SceneLightCommonDesc& light) noexcept;
