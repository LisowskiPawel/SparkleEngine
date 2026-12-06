#pragma once

#include "/Engine/Material/MaterialTextureSlots.hlsli"
#include "/Engine/Resources/MaterialTextureMappingData.hlsli"

namespace MaterialShaderFlags
{
	static const uint Emissive = 1u << 5u;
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
	uint Flags;
	uint4 TextureIndices0;
	uint4 TextureIndices1;
	MaterialTextureMappingData TextureMappings[MaterialTextures::TextureSlotCount];
};

StructuredBuffer<MaterialShaderData> SceneMaterials : register(t4099, space1);
