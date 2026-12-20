#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Scene/Lighting/SceneLightKind.h"

#include "Core/Public/Math/MathUtils.h"

#include <DirectXMath.h>

#include <string>
#include <variant>

struct SceneLightCommonDesc
{
	std::string name;
	DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
	DirectX::XMFLOAT3 color = {1.0f, 1.0f, 1.0f};
	bool bVisible = true;
};

struct SceneDirectionalLightDesc
{
	DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 0.0f};
	float illuminance = 1.0f;
	float angularSizeRadians = 0.009308f;
	bool bCastShadow = true;
};

struct PointLightDesc
{
	float luminousIntensity = 1.0f;
	float range = 0.0f;
	float radius = 0.05f;
	DirectX::XMFLOAT3 distanceAttenuationCoefficients = {0.0f, 0.0f, 1.0f};
	bool bCastShadow = true;
};

struct SpotLightDesc
{
	DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 0.0f};
	float luminousIntensity = 1.0f;
	float range = 0.0f;
	float radius = 0.05f;
	DirectX::XMFLOAT3 distanceAttenuationCoefficients = {0.0f, 0.0f, 1.0f};
	float innerAngleRadians = 0.0f;
	float outerAngleRadians = DirectX::XM_PIDIV4;
	bool bCastShadow = true;
};

struct RectLightDesc
{
	DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 0.0f};
	float luminance = 1.0f;
	float width = 1.0f;
	DirectX::XMFLOAT3 tangent = {1.0f, 0.0f, 0.0f};
	float height = 1.0f;
	bool bCastShadow = true;
};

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
};
