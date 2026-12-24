#pragma once

#include "/Engine/RayTracing/RayEndpoints.hlsli"
#include "/Engine/RayTracing/RayTracingHitSurface.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

RayTracingHitSurfaceData ReconstructRayTracingHitSurface(RayTracingTraceResult trace, bool bEvaluatePreviousPosition)
{
	RayTracingHitSurfaceData surface = (RayTracingHitSurfaceData) 0;
	if (trace.Hit == 0u)
	{
		return surface;
	}

	const RayTracingHitTriangle hitTriangle = LoadRayTracingHitTriangle(trace.InstanceId, trace.PrimitiveIndex, trace.Barycentrics);
	const bool bTwoSided = (hitTriangle.Material.Flags & MaterialShaderFlags::DoubleSided) != 0u;
	if (trace.FrontFace == 0u && !bTwoSided)
	{
		return surface;
	}

	const MeshInstanceData mesh = MeshInstances[trace.InstanceId];
	const RayTracingEvaluatedTriangle evaluatedTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, JointMatrices);
	const float3 positionObject = InterpolateRayTracingPosition(evaluatedTriangle, hitTriangle.BarycentricWeights);
	const float3 normalObject = cross(evaluatedTriangle.V1.Position - evaluatedTriangle.V0.Position, evaluatedTriangle.V2.Position - evaluatedTriangle.V0.Position);
	const float3 outwardGeometricNormal = RayEndpoints::TransformGeometricNormal(normalObject, mesh);
	const float faceSign = trace.FrontFace != 0u ? 1.0f : -1.0f;

	surface.Surface = SampleRayTracingMaterial(hitTriangle, EmissiveEnabled != 0u);
	float3 tangentWorld;
	surface.NormalWorld = faceSign * EvaluateRayTracingShadingNormal(hitTriangle, evaluatedTriangle, mesh, outwardGeometricNormal, surface.Surface.NormalTangent, tangentWorld);
	surface.TangentWorld = faceSign * tangentWorld;
	surface.GeometricNormalWorld = faceSign * outwardGeometricNormal;
	surface.PositionWorld = RayEndpoints::TransformPosition(positionObject, mesh.WorldMatrix);
	surface.PositionError = RayEndpoints::SurfaceErrorBound(evaluatedTriangle, mesh, positionObject, surface.PositionWorld, normalObject);
	surface.AlphaMode = hitTriangle.Material.AlphaMode;
	surface.GpuSceneSlot = mesh.GpuSceneSlot;
	surface.bValid = dot(surface.NormalWorld, surface.GeometricNormalWorld) > 0.0f;

	if (bEvaluatePreviousPosition)
	{
		const RayTracingEvaluatedTriangle previousTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, PreviousJointMatrices);
		const float3 previousPositionObject = InterpolateRayTracingPosition(previousTriangle, hitTriangle.BarycentricWeights);
		surface.PreviousPositionWorld = RayEndpoints::TransformPosition(previousPositionObject, mesh.PreviousWorldMatrix);
	}
	return surface;
}
