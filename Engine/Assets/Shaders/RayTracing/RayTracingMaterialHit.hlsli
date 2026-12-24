#pragma once

#include "/Engine/Geometry/Basis.hlsli"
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
	const MaterialShaderData materialData = hitTriangle.Material;
	const bool bTwoSided = (materialData.Flags & MaterialShaderFlags::DoubleSided) != 0u;
	if (trace.FrontFace == 0u && !bTwoSided)
	{
		return surface;
	}

	const MeshInstanceData mesh = MeshInstances[trace.InstanceId];
	const RayTracingEvaluatedTriangle evaluatedTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, JointMatrices);
	const float3 positionObject = InterpolateRayTracingPosition(evaluatedTriangle, hitTriangle.BarycentricWeights);
	const float3 positionWorld = RayEndpoints::TransformPosition(positionObject, mesh.WorldMatrix);
	const float3 normalObject = cross(evaluatedTriangle.V1.Position - evaluatedTriangle.V0.Position, evaluatedTriangle.V2.Position - evaluatedTriangle.V0.Position);
	const float3 outwardGeometricNormal = RayEndpoints::TransformGeometricNormal(normalObject, mesh);

	const float faceSign = trace.FrontFace != 0u ? 1.0f : -1.0f;
	const float3 geometricNormal = outwardGeometricNormal * faceSign;

	float3 vertexNormal;
	float3 tangentWorld;
	float3 bitangentWorld;
	BuildRayTracingShadingFrame(hitTriangle, evaluatedTriangle, mesh, outwardGeometricNormal, vertexNormal, tangentWorld, bitangentWorld);

	const float2 texCoord0 = InterpolateRayTracingHitTexCoord0(hitTriangle);
	const float4 vertexColor = InterpolateRayTracingHitColor(hitTriangle);
	const MaterialSurfaceSample material = SampleRayTracingMaterial(materialData, texCoord0, vertexColor, EmissiveEnabled != 0u);

	float3 shadingNormal = TransformTangentNormalToWorld(material.NormalTangent, vertexNormal, tangentWorld, bitangentWorld);
	shadingNormal *= faceSign;
	tangentWorld *= faceSign;

	if (dot(shadingNormal, geometricNormal) <= 0.0f)
	{
		return surface;
	}

	surface.bValid = true;
	surface.PositionWorld = positionWorld;
	surface.PreviousPositionWorld = positionWorld;

	surface.GeometricNormalWorld = geometricNormal;
	surface.PositionError = RayEndpoints::SurfaceErrorBound(evaluatedTriangle, mesh, positionObject, positionWorld, normalObject);
	surface.NormalWorld = shadingNormal;
	surface.TangentWorld = tangentWorld;

	surface.BaseColor = material.BaseColor.rgb;
	surface.EmissiveColor = material.Emissive;
	surface.SubsurfaceColor = material.SubsurfaceColor;
	surface.Roughness = material.Roughness;
	surface.Metallic = material.Metallic;
	surface.DielectricF0 = materialData.F0;
	surface.AmbientOcclusion = material.AmbientOcclusion;
	surface.Alpha = material.BaseColor.a;
	surface.SubsurfaceStrength = material.SubsurfaceStrength;
	surface.AlphaMode = materialData.AlphaMode;

	surface.GpuSceneSlot = mesh.GpuSceneSlot;

	if (bEvaluatePreviousPosition)
	{
		const RayTracingEvaluatedTriangle previousTriangle = EvaluateRayTracingTriangle(hitTriangle, mesh, PreviousJointMatrices);
		const float3 previousPositionObject = InterpolateRayTracingPosition(previousTriangle, hitTriangle.BarycentricWeights);
		surface.PreviousPositionWorld = RayEndpoints::TransformPosition(previousPositionObject, mesh.PreviousWorldMatrix);
	}
	return surface;
}
