#pragma once

#include "Assets/Public/Cooked/CookedTextureReference.h"

#include <DirectXMath.h>

struct SceneSkyDesc
{
	bool bEnabled = true;
	DirectX::XMFLOAT3 color{1.0f, 1.0f, 1.0f};
	float brightness = 1.0f;
	Assets::CookedTextureReference skyTexture{{}, TextureGroup::HdrColor};
};
