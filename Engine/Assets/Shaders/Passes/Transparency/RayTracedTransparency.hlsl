// Blends every transparent surface a camera ray crosses over the lit image, from front to back.

#include "/Engine/Passes/Transparency/TransparentLayerShading.hlsli"
#include "/Engine/RayTracing/TransparentLayers.hlsli"

RWTexture2D<float4> SceneColor;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	const float sceneDepth = LoadSceneDepth(pixelCoord);
	RayDesc ray = ComputePixelRay(pixelCoord);
	if (!SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ))
	{
		ray.TMax = distance(ray.Origin, ReconstructGBufferWorldPosition(pixelCoord, sceneDepth));
	}

	InteriorList inAir = (InteriorList) 0;
	float3 radiance = 0.0f.xxx;
	float3 transmittance = 1.0f.xxx;
	bool bBlended = false;
	[loop]
	for (uint count = 0u; count < TransparentLayers::MaximumCount; ++count)
	{
		const SolidTransport::Segment layer = TransparentLayers::TakeNext(SceneTlas, RayTracingInstanceMaskBlended, ray, inAir);
		if (!layer.bFound)
		{
			break;
		}
		const TransparentLayerShading shading = ShadeTransparentLayer(layer.Hit.Surface, layer.NormalWorld, layer.Hit.PositionWorld, pixelCoord, layer.Hit.GpuSceneSlot);
		radiance += transmittance * shading.Radiance;
		transmittance *= shading.Transmittance;
		bBlended = true;
	}

	if (bBlended)
	{
		SceneColor[pixelCoord] = float4(radiance + transmittance * SceneColor[pixelCoord].rgb, 1.0f);
	}
}
