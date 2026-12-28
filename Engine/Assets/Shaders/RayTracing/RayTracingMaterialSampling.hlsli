// Evaluates the material of a ray hit from its textures.

#pragma once

#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Material/MaterialTextureTable.hlsli"
#include "/Engine/RayTracing/RayTracingHitData.hlsli"

float4 SampleRayTracingMaterialTexture(MaterialShaderData material, uint textureSlot, float2 uv)
{
	const bool bHasTexture = MaterialTextures::HasTexture(material.TextureFlags, textureSlot);
	if (!bHasTexture)
	{
		return 1.0f.xxxx;
	}

	const uint textureIndex = material.TextureIndices[textureSlot];
	const MaterialTextureMappingData mapping = material.TextureMappings[textureSlot];
	const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
	const float4 rayTracingMaterialTexture = MaterialTextures::SampleBaseLevelBilinear(textureIndex, mappedUv, mapping.AddressModes);
	return rayTracingMaterialTexture;
}

bool ResolveRayTracingCandidateAlpha(uint instanceId, uint primitiveIndex, float2 barycentrics, bool bFrontFace)
{
	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(instanceId, primitiveIndex, barycentrics);
	const MaterialShaderData material = hitTriangle.Material;
	const bool bDiscardBackFace = !bFrontFace && (material.Flags & MaterialShaderFlags::DoubleSided) == 0u;
	if (bDiscardBackFace)
	{
		return false;
	}

	const bool bNotMask = material.AlphaMode != MaterialAlpha::Mask;
	if (bNotMask)
	{
		return true;
	}

	const float textureAlpha = SampleRayTracingMaterialTexture(material, MaterialTextures::TextureSlotBaseColor, hitTriangle.TexCoord0).a;
	const bool bRayTracingCandidateAlpha = material.BaseColor.a * textureAlpha * hitTriangle.Color.a >= material.AlphaCutoff;
	return bRayTracingCandidateAlpha;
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
	const MaterialSurfaceSample rayTracingMaterial = EvaluateSurface(material, baseColor, texels, bEvaluateEmissive);
	return rayTracingMaterial;
}
