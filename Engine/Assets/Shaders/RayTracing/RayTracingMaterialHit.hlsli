// Reconstructs the shaded surface a scene ray hit: position, normals, material and the bound on its position error.

#pragma once

#include "/Engine/RayTracing/RayEndpoints.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

struct RayTracingHitSurfaceData
{
	float3 PositionWorld;
	float3 PreviousPositionWorld;
	float PositionError;
	SurfaceFrame Frame;
	MaterialSurfaceSample Surface;
	uint GpuSceneSlot;
};

RayTracingHitSurfaceData ReconstructRayTracingHitSurface(RayTracingTraceResult trace, bool bEvaluatePreviousPosition)
{
	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(trace.InstanceId, trace.PrimitiveIndex, trace.Barycentrics);
	const MeshInstanceData mesh = MeshInstances[trace.InstanceId];
	const RayTracingEvaluatedTriangle evaluatedTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, JointMatrices);
	const float3 positionObject = InterpolateRayTracingPosition(evaluatedTriangle, hitTriangle.BarycentricWeights);

	const float3 normalObject = cross(evaluatedTriangle.V1.Position - evaluatedTriangle.V0.Position, evaluatedTriangle.V2.Position - evaluatedTriangle.V0.Position);
	const float3 outwardGeometricNormal = RayEndpoints::TransformGeometricNormal(normalObject, mesh);
	const float faceSign = trace.FrontFace != 0u ? 1.0f : -1.0f;

	RayTracingHitSurfaceData surface = (RayTracingHitSurfaceData) 0;
	surface.Surface = SampleRayTracingMaterial(hitTriangle, EmissiveEnabled != 0u);
	surface.Frame = EvaluateRayTracingFrame(hitTriangle, evaluatedTriangle, mesh, outwardGeometricNormal, surface.Surface.NormalTangent, faceSign);

	surface.PositionWorld = RayEndpoints::TransformPosition(positionObject, mesh.WorldMatrix);
	surface.PositionError = RayEndpoints::SurfaceErrorBound(evaluatedTriangle, mesh, positionObject, surface.PositionWorld, normalObject);
	surface.GpuSceneSlot = mesh.GpuSceneSlot;

	if (bEvaluatePreviousPosition)
	{
		const RayTracingEvaluatedTriangle previousTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, PreviousJointMatrices);
		const float3 previousPositionObject = InterpolateRayTracingPosition(previousTriangle, hitTriangle.BarycentricWeights);
		surface.PreviousPositionWorld = RayEndpoints::TransformPosition(previousPositionObject, mesh.PreviousWorldMatrix);
	}

	return surface;
}
