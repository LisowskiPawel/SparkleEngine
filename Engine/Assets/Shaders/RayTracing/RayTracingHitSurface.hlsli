#pragma once

#include "/Engine/Material/MaterialSurface.hlsli"

struct RayTracingHitSurfaceData
{
	bool bValid;
	float3 PositionWorld;
	float3 PreviousPositionWorld;
	float3 GeometricNormalWorld;
	float PositionError;
	float3 NormalWorld;
	float3 TangentWorld;
	MaterialSurfaceSample Surface;
	uint AlphaMode;
	uint GpuSceneSlot;
};
