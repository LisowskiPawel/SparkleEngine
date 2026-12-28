// The G-buffer pixel layout: which surface property each target stores and how a surface or the sky is encoded into it.

#pragma once

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Passes/GBuffer/GBufferDirections.hlsli"
#include "/Engine/Resources/RenderViewModeConstants.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

// One encoded pixel. The raster path returns it as render targets; the ray-traced path stores it through UAVs.
struct GBufferPixel
{
	float4 BaseColor : SV_Target0;
	float4 WorldPixelNormal : SV_Target1;
	float4 WorldVertexNormal : SV_Target2;
	float4 Material : SV_Target3;
	float4 Emissive : SV_Target4;
	float4 Subsurface : SV_Target5;
	float2 MotionVector : SV_Target6;
	uint InstanceIdentity : SV_Target7;
};

namespace GBufferPacking
{
	GBufferPixel EncodeSurface(MaterialSurfaceSample surface, SurfaceFrame frame, float2 motionVector, uint gpuSceneSlot)
	{
		const SurfaceMaterial material = surface.Material;

		GBufferPixel pixel;
		pixel.BaseColor = float4(material.BaseColor, material.Transmission);

		// DLSS reads the mapped normal and roughness directly. XY and ZW of the next target hold the
		// interpolated vertex normal and the triangle normal respectively, including in history.
		pixel.WorldPixelNormal = float4(frame.WorldPixelNormal, material.Roughness);
		const float2 vertex = GBufferDirections::Encode(frame.WorldVertexNormal);
		const float2 geometric = GBufferDirections::Encode(frame.WorldGeometricNormal);
		pixel.WorldVertexNormal = float4(vertex, geometric);

		pixel.Material = float4(material.Metallic, surface.AmbientOcclusion, material.DielectricF0, 0.0f);
		const bool bShowTangent = RenderViewModeIndex == (uint) RenderViewMode::GBufferWorldTangent;
		const float tangent = bShowTangent ? GBufferDirections::PackTangent(frame.WorldTangent) : 0.0f;
		pixel.Emissive = float4(surface.Emissive, tangent);
		pixel.Subsurface = float4(material.SubsurfaceColor, material.SubsurfaceStrength);
		pixel.MotionVector = motionVector;
		pixel.InstanceIdentity = gpuSceneSlot + 1u;
		return pixel;
	}

	GBufferPixel EncodeSky()
	{
		GBufferPixel pixel = (GBufferPixel) 0;
		pixel.Material = float4(0.0f, 1.0f, 0.04f, 0.0f);
		return pixel;
	}
}
