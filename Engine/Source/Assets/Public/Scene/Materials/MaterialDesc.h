// Describes the surface appearance of one material.

#pragma once

#include "Assets/Public/Scene/Textures/TextureProperties.h"

#include <DirectXMath.h>

#include <cstdint>
#include <string>
#include <vector>

enum class AlphaMode : std::uint32_t
{
	Opaque = 0,
	Mask = 1,
	Blend = 2,
};

struct MaterialProperties
{
	AlphaMode AlphaMode = AlphaMode::Opaque;
	DirectX::XMFLOAT4 BaseColor = {1.0f, 1.0f, 1.0f, 1.0f};
	float Metallic = 0.0f;
	float Roughness = 0.5f;
	float F0 = 0.04f;

	DirectX::XMFLOAT3 SubsurfaceColor = {0.0f, 0.0f, 0.0f};
	float SubsurfaceStrength = 0.0f;

	// Share of the light entering the surface that passes it unscattered, tinted by the base colour (glTF
	// KHR_materials_transmission).
	float TransmissionFactor = 0.0f;

	// A thin wall bends no light. Any other transmissive surface bounds a solid body, whose mesh has to be closed (glTF
	// KHR_materials_volume).
	bool bThinWalled = true;

	float AlphaCutoff = 0.5f;

	// Candela per square metre, the unit glTF gives emission.
	DirectX::XMFLOAT3 EmissiveColor = {0.0f, 0.0f, 0.0f};
	bool bDoubleSided = false;
};

struct MaterialTextureReference
{
	std::string TexturePath;
	TextureGroup TextureGroup = TextureGroup::Diffuse;
	TextureCoordinateMapping Mapping;
};

struct MaterialDesc
{
	MaterialProperties Properties;
	std::vector<MaterialTextureReference> TextureReferences;
};
