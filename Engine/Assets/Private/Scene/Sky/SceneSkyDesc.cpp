#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

bool SceneSkyDesc::operator==(const SceneSkyDesc& other) const noexcept
{
	const bool bSameColor = DirectX::XMVector3Equal(DirectX::XMLoadFloat3(&color), DirectX::XMLoadFloat3(&other.color));
	const bool bSameLighting = bSameColor && brightness == other.brightness;
	const bool bSameSource = bEnabled == other.bEnabled && texturePath == other.texturePath;
	return bSameLighting && bSameSource;
}
