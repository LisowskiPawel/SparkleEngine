// The material record shared with the CPU, and the scene buffer that holds one per material.

#pragma once

#include "/Engine/Material/MaterialShaderFlags.hlsli"
#include "/Engine/Material/MaterialTextureSlots.hlsli"
#include "/Engine/Resources/MaterialTextureMappingData.hlsli"

// Values of MaterialShaderData::AlphaMode.
namespace MaterialAlpha
{
	static const uint Mask = 1u;
	static const uint Blend = 2u;
}

struct MaterialShaderData
{
	float4 BaseColor;
	float3 EmissiveColor;
	float Metallic;
	float Roughness;
	float F0;

	float AlphaCutoff;
	uint AlphaMode;
	uint TextureFlags;

	float3 SubsurfaceColor;
	float SubsurfaceStrength;
	float TransmissionFactor;
	uint Flags;

	uint TextureIndices[MaterialTextures::TextureSlotCount];
	MaterialTextureMappingData TextureMappings[MaterialTextures::TextureSlotCount];
};

StructuredBuffer<MaterialShaderData> SceneMaterials : register(t4099, space1);
