// Describes the sky that lights a level.

#pragma once

#include <DirectXMath.h>

#include <string>

// A picture of the whole sky around the level.
struct SkyImage
{
	// Candela per square metre of a texel of value one. The default calibrates the engine's own evening sky, sun 10 degrees
	// up, to the 8.1 klx the IES daylight model gives a horizontal surface under a partly cloudy sky.
	float Luminance = 2464.0f;
	// Turns this picture alone. See SceneSkyDesc::rotationRadians.
	float RotationRadians = 0.0f;
	std::string TexturePath;
};

struct SceneSkyDesc
{
	bool bEnabled = true;
	DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
	// Turns the whole sky about the up axis, from +X toward +Z.
	float RotationRadians = 0.0f;

	SkyImage Image;

	// The light of both images adds up, so one sky can turn into another. Only a running world has a second one: levels do
	// not store it.
	SkyImage SecondImage{.Luminance = 0.0f};
	// The picture whose turn comes after the second one. It loads ahead and is not drawn, so a moving sky never waits for it.
	std::string NextTexturePath;
};
