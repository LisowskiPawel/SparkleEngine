#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"

// One encoded pixel. The raster path returns it as render targets; the ray-traced path stores it through UAVs.
struct GBufferPixel
{
	float4 BaseColor : SV_Target0;
	float4 WorldNormal : SV_Target1;
	float4 WorldTangent : SV_Target2;
	float4 Material : SV_Target3;
	float4 Emissive : SV_Target4;
	float4 Subsurface : SV_Target5;
	float2 MotionVector : SV_Target6;
	uint InstanceIdentity : SV_Target7;
};

namespace GBufferPacking
{
	GBufferPixel EncodeSurface(MaterialSurfaceSample surface, uint alphaMode, float3 normalWorld, float3 tangentWorld, float2 motionVector, uint gpuSceneSlot)
	{
		const SurfaceMaterial material = surface.Material;

		GBufferPixel pixel;
		pixel.BaseColor = float4(material.BaseColor, alphaMode == MaterialAlpha::Blend ? surface.Alpha : 1.0f);
		pixel.WorldNormal = float4(SafeNormalize(normalWorld), 0.0f);
		pixel.WorldTangent = float4(SafeNormalize(tangentWorld), 1.0f);
		pixel.Material = float4(material.Metallic, material.Roughness, surface.AmbientOcclusion, material.DielectricF0);
		pixel.Emissive = float4(surface.Emissive, 0.0f);
		pixel.Subsurface = float4(material.SubsurfaceColor, material.SubsurfaceStrength);
		pixel.MotionVector = motionVector;
		pixel.InstanceIdentity = GBufferWriteInstanceIdentity != 0u ? gpuSceneSlot + 1u : 0u;
		return pixel;
	}

	GBufferPixel EncodeSky()
	{
		GBufferPixel pixel = (GBufferPixel) 0;
		pixel.BaseColor = float4(0.0f.xxx, 1.0f);
		pixel.WorldNormal = float4(0.0f, 0.0f, 1.0f, 0.0f);
		pixel.Material = float4(0.0f, 1.0f, 1.0f, 0.04f);
		return pixel;
	}
}
