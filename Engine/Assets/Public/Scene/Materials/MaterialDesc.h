#pragma once

#include "Assets/Public/Cooked/AlphaMode.h"
#include "Assets/Public/Cooked/TextureGroup.h"
#include "Assets/Public/Cooked/CookedTextureReference.h"
#include "Assets/Public/AssetsAPI.h"

#include <DirectXMath.h>
#include <vector>

struct MaterialDesc
{
	DirectX::XMFLOAT4 baseColor = {1.0f, 1.0f, 1.0f, 1.0f};
	float metallic = 0.0f;
	float roughness = 0.5f;
	float f0 = 0.04f;
	DirectX::XMFLOAT3 subsurfaceColor = {0.0f, 0.0f, 0.0f};
	float subsurfaceStrength = 0.0f;
	DirectX::XMFLOAT3 emissiveColor = {0.0f, 0.0f, 0.0f};
	AlphaMode alphaMode = AlphaMode::Opaque;
	float alphaCutoff = 0.5f;
	bool bDoubleSided = false;

	std::vector<Assets::CookedTextureReference> textureReferences;

	SPARKLE_ASSETS_API const Assets::CookedTextureReference* FindTextureReference(TextureGroup textureGroup) const noexcept;
};
