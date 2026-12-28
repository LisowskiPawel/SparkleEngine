// Blends every transparent surface a camera ray crosses over the lit image, from front to back.

#include "/Engine/Passes/Transparency/TransparentLayerShading.hlsli"
#include "/Engine/RayTracing/TransparentLayers.hlsli"

RWTexture2D<float4> SceneColor;

RayDesc MakeTransparencyRay(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	RayDesc ray = ComputePixelRay(pixelCoord);
	const bool bIsSkyDepth = SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ);
	if (!bIsSkyDepth)
	{
		const float3 opaquePosition = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
		ray.TMax = distance(ray.Origin, opaquePosition);
	}

	return ray;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsPixelInViewport = IsPixelInViewport(pixelCoord);
	if (!bIsPixelInViewport)
	{
		return;
	}

	RayDesc ray = MakeTransparencyRay(pixelCoord);
	float3 radiance = 0.0f.xxx;
	float3 transmittance = 1.0f.xxx;
	bool bBlended = false;

	[loop]
	for (uint count = 0u; count < TransparentLayers::MaximumCount && any(transmittance > 0.0f); ++count)
	{
		RayTracingHitSurfaceData layer;
		const bool bFound = TransparentLayers::TakeNext(SceneTlas, RayTracingInstanceMaskBlended, ray, layer);
		if (!bFound)
		{
			break;
		}

		const TransparentLayerShading shading = ShadeTransparentLayer(layer.Surface, layer.NormalWorld, layer.PositionWorld, pixelCoord, layer.GpuSceneSlot);
		radiance += transmittance * shading.Radiance;
		transmittance *= shading.Transmittance;
		bBlended = true;
	}

	if (bBlended)
	{
		SceneColor[pixelCoord] = float4(radiance + transmittance * SceneColor[pixelCoord].rgb, 1.0f);
	}
}
