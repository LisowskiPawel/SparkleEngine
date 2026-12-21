#pragma once

#include <DirectXMath.h>
#include <string>

struct SceneSkyDesc
{
	bool bEnabled = true;
	DirectX::XMFLOAT3 color{1.0f, 1.0f, 1.0f};
	float brightness = 1.0f;
	std::string texturePath;
};
