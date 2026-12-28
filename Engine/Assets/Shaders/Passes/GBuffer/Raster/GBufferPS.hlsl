// Shades one rasterized pixel of the scene into the G-buffer.

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterVertexNormal.hlsli"

void main(in GBufferVertexOutput input, bool bIsFrontFace : SV_IsFrontFace, out GBufferPixel output)
{
	const float faceSign = bIsFrontFace ? 1.0f : -1.0f;
	const float3 vertexNormal = EvaluateRasterVertexNormal(input, faceSign);
	const MaterialShaderData material = SceneMaterials[MaterialSlot];
	const MaterialSurfaceSample surface = RasterMaterial::Sample(material, input.TexCoord, input.Color);

	const float3 tangentWorld = OrthonormalizeTangent(input.TangentWorld.xyz, vertexNormal);
	const float3 normalWorld = TransformTangentNormalToWorld(surface.NormalTangent, vertexNormal, tangentWorld, input.TangentWorld.w);
	const float2 motionVector = MotionVectors::Compute(input.Position.xy, input.PrevClipPosition);

	output = GBufferPacking::EncodeSurface(surface, normalWorld * faceSign, tangentWorld * faceSign, motionVector, input.GpuSceneSlot);
}
