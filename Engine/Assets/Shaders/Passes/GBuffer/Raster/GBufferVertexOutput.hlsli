// What the G-buffer vertex stage hands to the pixel stage for every rasterized vertex.

#pragma once

struct GBufferVertexOutput
{
	float4 SystemPosition : SV_POSITION;
	float2 Uv : TEXCOORD0;
	float3 WorldVertexNormal : TEXCOORD1;
	float4 WorldTangent : TEXCOORD2;
	float4 Color : TEXCOORD3;
	float4 PreviousClipPosition : TEXCOORD4;
	float3 WorldPosition : TEXCOORD5;
	nointerpolation uint GpuSceneSlot : TEXCOORD6;
};
