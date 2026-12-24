#pragma once

#include "/Engine/Material/SurfaceMaterial.hlsli"

struct RayTracingPathSurface
{
	float3 PositionWorld;
	float PositionError;
	float3 GeometricNormalWorld;
	float3 NormalWorld;
	float3 ViewDirWorld;
	SurfaceMaterial Material;
};
