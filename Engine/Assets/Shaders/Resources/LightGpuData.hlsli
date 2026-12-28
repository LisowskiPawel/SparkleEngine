// The analytic light records shared with the CPU, and the scene buffers that hold them.

#pragma once

struct DirectionalLightGpuData
{
	float3 WorldDirection;
	// Illuminance in lux.
	float Illuminance;
	float3 Color;
	float AngularSizeRadians;
	uint CastShadow;
	uint3 Padding;
};

struct PointLightGpuData
{
	float3 WorldPosition;
	float Range;
	float3 Color;
	// Luminous intensity in candela.
	float LuminousIntensity;
	float Radius;
	uint CastShadow;
	uint2 Padding;
};

struct SpotLightGpuData
{
	float3 WorldPosition;
	float Range;
	float3 WorldDirection;
	float InnerAngleCosine;
	float3 Color;
	// Luminous intensity in candela.
	float LuminousIntensity;
	float Radius;
	float OuterAngleCosine;
	uint CastShadow;
	uint Padding;
};

struct RectLightGpuData
{
	float3 WorldPosition;
	float Width;
	float3 WorldDirection;
	float Height;
	float3 WorldTangent;
	// Luminance in candela per square meter.
	float Luminance;
	float3 Color;
	uint CastShadow;
};

StructuredBuffer<DirectionalLightGpuData> DirectionalLights;
StructuredBuffer<PointLightGpuData> PointLights;
StructuredBuffer<SpotLightGpuData> SpotLights;
StructuredBuffer<RectLightGpuData> RectLights;
