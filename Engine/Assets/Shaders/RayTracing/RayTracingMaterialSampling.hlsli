#pragma once

#include "/Engine/Material/MaterialTextureTable.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/RayTracing/RayTracingHitData.hlsli"

Texture2D MaterialTextureTable[MaterialTextureTableFixedCapacity] : register(t0, space1);

float4 SampleRayTracingMaterialTexture(MaterialShaderData material, uint textureSlot, float2 uv)
{
	const uint textureIndex = MaterialTextures::ResolveTextureIndex(material.TextureIndices0, material.TextureIndices1, textureSlot);
	const MaterialTextureMappingData mapping = material.TextureMappings[textureSlot];
	const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
	return MaterialTextures::SampleBaseLevelBilinear(MaterialTextureTable, textureIndex, mappedUv, mapping.AddressModes);
}

bool PassesRayTracingMaterialAlpha(MaterialShaderData material, float2 texCoord0, float4 vertexColor)
{
	if (material.AlphaMode != MaterialAlpha::Mask)
	{
		return true;
	}

	float alpha = material.BaseColor.a;
	if (MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotBaseColor))
	{
		alpha *= SampleRayTracingMaterialTexture(material, MaterialTextures::TextureSlotBaseColor, texCoord0).a;
	}
	return alpha * vertexColor.a >= material.AlphaCutoff;
}

bool ResolveRayTracingCandidateAlpha(uint instanceId, uint primitiveIndex, float2 barycentrics, bool bFrontFace)
{
	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(instanceId, primitiveIndex, barycentrics);
	if (!bFrontFace && (hitTriangle.Instance.Flags & RayTracingHitData::InstanceFlagTwoSided) == 0u)
	{
		return false;
	}

	const float2 texCoord0 = InterpolateRayTracingHitTexCoord0(hitTriangle);
	const float4 vertexColor = InterpolateRayTracingHitColor(hitTriangle);
	return PassesRayTracingMaterialAlpha(hitTriangle.Material, texCoord0, vertexColor);
}

float4 SampleRayTracingMaterialTexel(MaterialShaderData material, uint slot, float2 uv)
{
	return MaterialTextures::HasTexture(material.TextureFlags, slot) ? SampleRayTracingMaterialTexture(material, slot, uv) : 1.0f.xxxx;
}

MaterialSurfaceSample SampleRayTracingMaterial(MaterialShaderData material, float2 uv, float4 vertexColor, bool bEvaluateEmissive)
{
	using namespace MaterialTextures;
	float4 texels[TextureSlotCount];
	texels[TextureSlotBaseColor] = SampleRayTracingMaterialTexel(material, TextureSlotBaseColor, uv);
	texels[TextureSlotNormal] = SampleRayTracingMaterialTexel(material, TextureSlotNormal, uv);
	texels[TextureSlotRoughness] = SampleRayTracingMaterialTexel(material, TextureSlotRoughness, uv);
	texels[TextureSlotMetallic] = SampleRayTracingMaterialTexel(material, TextureSlotMetallic, uv);
	texels[TextureSlotOcclusion] = SampleRayTracingMaterialTexel(material, TextureSlotOcclusion, uv);
	texels[TextureSlotEmissive] = bEvaluateEmissive ? SampleRayTracingMaterialTexel(material, TextureSlotEmissive, uv) : 1.0f.xxxx;
	texels[TextureSlotSubsurfaceColor] = SampleRayTracingMaterialTexel(material, TextureSlotSubsurfaceColor, uv);
	texels[TextureSlotSubsurfaceStrength] = SampleRayTracingMaterialTexel(material, TextureSlotSubsurfaceStrength, uv);
	const float4 baseColor = texels[TextureSlotBaseColor] * material.BaseColor;
	return EvaluateSurface(material, baseColor * vertexColor, texels, bEvaluateEmissive);
}
