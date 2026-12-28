// Shades one rasterized pixel of a transparent mesh for blending over the lit image.

#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterVertexNormal.hlsli"
#include "/Engine/Passes/Transparency/TransparentLayerShading.hlsli"

// Both outputs belong to the one attachment: the blend unit multiplies what is behind by the second and adds the first.
// D3D12 tells them apart by target, Vulkan by index at the same location.
struct TransparencyOutput
{
#ifdef __spirv__
	[[vk::location(0), vk::index(0)]]
#endif
	float4 Radiance : SV_Target0;
#ifdef __spirv__
	[[vk::location(0), vk::index(1)]]
#endif
	float4 Transmittance : SV_Target1;
};

TransparencyOutput main(in GBufferVertexOutput input, bool bIsFrontFace : SV_IsFrontFace)
{
	const float faceSign = bIsFrontFace ? 1.0f : -1.0f;
	const float3 vertexNormal = EvaluateRasterVertexNormal(input, faceSign);
	const MaterialSurfaceSample surface = RasterMaterial::Sample(SceneMaterials[MaterialSlot], input.TexCoord, input.Color);
	const float3 tangentWorld = OrthonormalizeTangent(input.TangentWorld.xyz, vertexNormal);
	const float3 normalWorld = TransformTangentNormalToWorld(surface.NormalTangent, vertexNormal, tangentWorld, input.TangentWorld.w);

	const uint2 pixelCoord = uint2(input.Position.xy);
	const float viewDepth = SceneDepthEncoding::LinearizeDeviceZ(input.Position.z, ProjectionMTX);
	const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, viewDepth);
	const TransparentLayerShading shading = ShadeTransparentLayer(surface, normalWorld * faceSign, positionWorld, pixelCoord, input.GpuSceneSlot);

	TransparencyOutput output;
	output.Radiance = float4(shading.Radiance, 1.0f);
	output.Transmittance = float4(shading.Transmittance, 1.0f);
	return output;
}
