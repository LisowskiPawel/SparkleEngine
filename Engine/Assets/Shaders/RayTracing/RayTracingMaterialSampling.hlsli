#pragma once

#include "/Engine/Material/MaterialTextureTable.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/RayTracing/RayTracingHitData.hlsli"

float4 SampleRayTracingMaterialTexture(MaterialShaderData material, uint textureSlot, float2 uv)
{
	if (!MaterialTextures::HasTexture(material.TextureFlags, textureSlot))
	{
		return 1.0f.xxxx;
	}

	const uint textureIndex = MaterialTextures::ResolveTextureIndex(material.TextureIndices0, material.TextureIndices1, textureSlot);
	const MaterialTextureMappingData mapping = material.TextureMappings[textureSlot];
	const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
	return MaterialTextures::SampleBaseLevelBilinear(textureIndex, mappedUv, mapping.AddressModes);
}

bool ResolveRayTracingCandidateAlpha(uint instanceId, uint primitiveIndex, float2 barycentrics, bool bFrontFace)
{
	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(instanceId, primitiveIndex, barycentrics);
	const MaterialShaderData material = hitTriangle.Material;
	if (!bFrontFace && (material.Flags & MaterialShaderFlags::DoubleSided) == 0u)
	{
		return false;
	}

	if (material.AlphaMode != MaterialAlpha::Mask)
	{
		return true;
	}

	const float textureAlpha = SampleRayTracingMaterialTexture(material, MaterialTextures::TextureSlotBaseColor, hitTriangle.TexCoord0).a;
	return material.BaseColor.a * textureAlpha * hitTriangle.Color.a >= material.AlphaCutoff;
}

MaterialSurfaceSample SampleRayTracingMaterial(RayTracingHitTriangle hitTriangle, bool bEvaluateEmissive)
{
	using namespace MaterialTextures;
	const MaterialShaderData material = hitTriangle.Material;
	float4 texels[TextureSlotCount];

	[unroll]
	for (uint slot = TextureSlotBaseColor; slot < TextureSlotCount; ++slot)
	{
		const bool bSampleSlot = slot != TextureSlotEmissive || bEvaluateEmissive;
		texels[slot] = bSampleSlot ? SampleRayTracingMaterialTexture(material, slot, hitTriangle.TexCoord0) : 1.0f.xxxx;
	}

	const float4 baseColor = texels[TextureSlotBaseColor] * material.BaseColor * hitTriangle.Color;
	return EvaluateSurface(material, baseColor, texels, bEvaluateEmissive);
}
