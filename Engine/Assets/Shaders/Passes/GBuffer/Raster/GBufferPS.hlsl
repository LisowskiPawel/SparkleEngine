// Shades one rasterized pixel of the scene into the G-buffer.

#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterSurface.hlsli"

void main(in GBufferVertexOutput input, bool bIsFrontFace : SV_IsFrontFace, out GBufferPixel output)
{
	MaterialSurfaceSample surface;
	const SurfaceFrame frame = EvaluateRasterSurface(input, bIsFrontFace, surface);
	const float2 motionVector = MotionVectors::Compute(input.SystemPosition.xy, input.PreviousClipPosition);

	output = GBufferPacking::EncodeSurface(surface, frame, motionVector, input.GpuSceneSlot);
}
