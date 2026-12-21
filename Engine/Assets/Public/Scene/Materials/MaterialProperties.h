#pragma once

#include "Assets/Public/Cooked/AlphaMode.h"

#include <DirectXMath.h>
#include <cstdint>

namespace Assets
{
	struct MaterialProperties
	{
		AlphaMode alphaMode = AlphaMode::Opaque;
		DirectX::XMFLOAT4 baseColor = {1.0f, 1.0f, 1.0f, 1.0f};
		float metallic = 0.0f;
		float roughness = 0.5f;
		float f0 = 0.04f;
		DirectX::XMFLOAT3 subsurfaceColor = {0.0f, 0.0f, 0.0f};
		float subsurfaceStrength = 0.0f;
		float alphaCutoff = 0.5f;
		DirectX::XMFLOAT3 emissiveColor = {0.0f, 0.0f, 0.0f};
		std::uint32_t doubleSided = 0;
	};
}
