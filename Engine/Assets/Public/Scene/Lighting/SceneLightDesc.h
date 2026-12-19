#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Scene/Lighting/PointLightDesc.h"
#include "Assets/Public/Scene/Lighting/RectLightDesc.h"
#include "Assets/Public/Scene/Lighting/SceneDirectionalLightDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightCommonDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightKind.h"
#include "Assets/Public/Scene/Lighting/SpotLightDesc.h"

#include <variant>

using SceneLightPayload = std::variant<std::monostate, SceneDirectionalLightDesc, PointLightDesc, SpotLightDesc, RectLightDesc>;

struct SceneLightDesc
{
	SceneLightCommonDesc common;
	SceneLightPayload payload;

	SPARKLE_ASSETS_API SceneLightKind GetKind() const noexcept;

	const SceneDirectionalLightDesc* GetDirectional() const noexcept { return std::get_if<SceneDirectionalLightDesc>(&payload); }

	SceneDirectionalLightDesc* GetDirectional() noexcept { return std::get_if<SceneDirectionalLightDesc>(&payload); }

	const PointLightDesc* GetPoint() const noexcept { return std::get_if<PointLightDesc>(&payload); }

	PointLightDesc* GetPoint() noexcept { return std::get_if<PointLightDesc>(&payload); }

	const SpotLightDesc* GetSpot() const noexcept { return std::get_if<SpotLightDesc>(&payload); }

	SpotLightDesc* GetSpot() noexcept { return std::get_if<SpotLightDesc>(&payload); }

	const RectLightDesc* GetRect() const noexcept { return std::get_if<RectLightDesc>(&payload); }

	RectLightDesc* GetRect() noexcept { return std::get_if<RectLightDesc>(&payload); }

	bool IsDirectional() const noexcept { return GetDirectional() != nullptr; }
};
