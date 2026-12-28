// Shades one rasterized pixel of a transparent mesh for blending over the lit image.

#include "/Engine/Passes/GBuffer/Raster/RasterSurface.hlsli"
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
	MaterialSurfaceSample surface;
	const SurfaceFrame frame = EvaluateRasterSurface(input, bIsFrontFace, surface);

	const uint2 pixelCoord = uint2(input.SystemPosition.xy);
	const float worldPositionError = GBufferWorldPositionError(input.WorldPosition, frame.WorldTriangleNormal);
	const TransparentLayerShading shading = ShadeTransparentLayer(surface, frame, input.WorldPosition, worldPositionError, pixelCoord, input.GpuSceneSlot);

	TransparencyOutput output;
	output.Radiance = float4(shading.Radiance, 1.0f);
	output.Transmittance = float4(shading.Transmittance, 1.0f);
	return output;
}
