#pragma once

// Field order and widths match the native ray pipeline payload.
struct RayTracingTraceResult
{
	float RayT;
	uint InstanceId;
	uint PrimitiveIndex;
	float2 Barycentrics;
	uint Hit;
	uint FrontFace;
};
