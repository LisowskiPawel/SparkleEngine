// Reconstructs the shaded surface a scene ray hit: position, normals, material and the bound on its position error.

#pragma once

#include "/Engine/RayTracing/RayEndpoints.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

struct RayTracingHitSurfaceData
{
	float3 WorldPosition;
	float3 PreviousWorldPosition;
	float WorldPositionError;
	SurfaceFrame Frame;
	MaterialSurfaceSample Surface;
	uint GpuSceneSlot;
};

RayTracingHitSurfaceData ReconstructRayTracingHitSurface(RayTracingTraceResult trace, bool bEvaluatePreviousPosition)
{
	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(trace.InstanceId, trace.PrimitiveIndex, trace.Barycentrics);
	const MeshInstanceData mesh = MeshInstances[trace.InstanceId];
	const RayTracingEvaluatedTriangle evaluatedTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, JointMatrices);
	const float3 objectPosition = InterpolateObjectPosition(evaluatedTriangle, hitTriangle.BarycentricWeights);

	RayTracingHitSurfaceData surface = (RayTracingHitSurfaceData) 0;
	surface.WorldPosition = RayEndpoints::TransformObjectToWorldPosition(objectPosition, mesh.ObjectToWorldMatrix);
	float3 outwardWorldTriangleNormal;
	RayEndpoints::EvaluateTrianglePlane(evaluatedTriangle, mesh, objectPosition, surface.WorldPosition, outwardWorldTriangleNormal, surface.WorldPositionError);

	surface.Surface = SampleRayTracingMaterial(hitTriangle, EmissiveEnabled != 0u);
	const float faceSign = trace.FrontFace != 0u ? 1.0f : -1.0f;
	surface.Frame = EvaluateRayTracingFrame(evaluatedTriangle, hitTriangle.BarycentricWeights, mesh, outwardWorldTriangleNormal, surface.Surface.TangentPixelNormal, faceSign);
	surface.GpuSceneSlot = mesh.GpuSceneSlot;

	if (bEvaluatePreviousPosition)
	{
		const RayTracingEvaluatedTriangle previousTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, PreviousJointMatrices);
		const float3 previousObjectPosition = InterpolateObjectPosition(previousTriangle, hitTriangle.BarycentricWeights);
		surface.PreviousWorldPosition = RayEndpoints::TransformObjectToWorldPosition(previousObjectPosition, mesh.PreviousObjectToWorldMatrix);
	}

	return surface;
}
