#ifndef SPARKLE_GBUFFER_UTILS_HLSLI
#define SPARKLE_GBUFFER_UTILS_HLSLI

#include "/Engine/Resources/ViewCameraUniformData.hlsli"

#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthUtils.hlsli"
#include "/Engine/Geometry/ScreenSpace.hlsli"

Texture2D GBufferBaseColor;
Texture2D GBufferWorldNormal;
Texture2D GBufferMaterial;
Texture2D GBufferEmissive;
Texture2D GBufferSubsurface;
Texture2D SceneDepth;

struct GBufferData
{
	float3 BaseColor;
	float Alpha;
	float3 NormalWorld;
	float SceneDepth;
	float Metallic;
	float Roughness;
	float AmbientOcclusion;
	float DielectricF0;
	float3 Emissive;
	float3 SubsurfaceColor;
	float SubsurfaceStrength;
};

bool HasSubsurface(GBufferData gBuffer)
{
	return gBuffer.SubsurfaceStrength > 0.0f && any(gBuffer.SubsurfaceColor > 0.0f);
}

bool IsSkyPixel(float sceneDepth)
{
	return SceneDepthUtils::IsSkyDepth(sceneDepth, FarZ);
}

float LoadSceneDepth(uint2 pixelCoord)
{
	return SceneDepth.Load(int3(pixelCoord, 0)).r;
}

GBufferData LoadGBuffer(uint2 pixelCoord)
{
	const int3 pixel = int3(pixelCoord, 0);
	const float4 baseColorSample = GBufferBaseColor.Load(pixel);
	const float4 normalSample = GBufferWorldNormal.Load(pixel);
	const float4 materialSample = GBufferMaterial.Load(pixel);
	const float4 emissiveSample = GBufferEmissive.Load(pixel);
	const float4 subsurfaceSample = GBufferSubsurface.Load(pixel);

	GBufferData gBuffer;
	gBuffer.BaseColor = saturate(baseColorSample.rgb);
	gBuffer.Alpha = baseColorSample.a;
	gBuffer.NormalWorld = SafeNormalize(normalSample.xyz);
	gBuffer.SceneDepth = LoadSceneDepth(pixelCoord);
	gBuffer.Metallic = saturate(materialSample.r);
	gBuffer.Roughness = saturate(materialSample.g);
	gBuffer.AmbientOcclusion = saturate(materialSample.b);
	gBuffer.DielectricF0 = saturate(materialSample.a);
	gBuffer.Emissive = max(emissiveSample.rgb, 0.0f);
	gBuffer.SubsurfaceColor = saturate(subsurfaceSample.rgb);
	gBuffer.SubsurfaceStrength = saturate(subsurfaceSample.a);
	return gBuffer;
}

float3 ReconstructGBufferWorldPosition(uint2 pixelCoord, float sceneDepth)
{
	const float2 ndc = PixelCenterToUnjitteredNdc(pixelCoord);
	const float deviceZ = SceneDepthUtils::DeviceZFromLinearDepth(sceneDepth, NearZ);
	const float4 positionClip = float4(ndc, deviceZ, 1.0f);
	const float4 positionView = mul(positionClip, InvProjectionMTX);
	const float4 positionWorld = mul(float4(positionView.xyz / positionView.w, 1.0f), InvViewMTX);
	return positionWorld.xyz / positionWorld.w;
}

struct GBufferSurface
{
	GBufferData GBuffer;
	float3 PositionWorld;
	float3 ViewDirectionWorld;
	float ViewDistance;
	bool bValid;
};

GBufferSurface LoadGBufferSurface(uint2 pixelCoord)
{
	GBufferSurface surface = (GBufferSurface) 0;
	surface.GBuffer = LoadGBuffer(pixelCoord);
	if (IsSkyPixel(surface.GBuffer.SceneDepth))
	{
		return surface;
	}

	surface.PositionWorld = ReconstructGBufferWorldPosition(pixelCoord, surface.GBuffer.SceneDepth);
	const float3 cameraToSurface = surface.PositionWorld - Position;
	surface.ViewDistance = length(cameraToSurface);
	surface.ViewDirectionWorld = surface.ViewDistance > 1.0e-5f ? -cameraToSurface / surface.ViewDistance : 0.0f.xxx;
	surface.bValid = true;
	return surface;
}

float3 SurfaceViewDirectionOrNormal(GBufferSurface surface)
{
	return surface.ViewDistance > 1.0e-5f ? surface.ViewDirectionWorld : surface.GBuffer.NormalWorld;
}

#endif
