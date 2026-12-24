#include "/Engine/Geometry/VertexOutput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"
#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"

void main(in VS::Output input, bool bIsFrontFace : SV_IsFrontFace, out GBufferPixel output)
{
	const MaterialShaderData material = SceneMaterials[MaterialSlot];
	const MaterialSurfaceSample surface = RasterMaterial::Sample(material, input.TexCoord);

	const float faceSign = bIsFrontFace ? 1.0f : -1.0f;
	const float3 vertexNormal = normalize(input.NormalWorld);
	const float3 tangentWorld = OrthonormalizeTangent(input.TangentWorld.xyz, vertexNormal);
	const float3 normalWorld = TransformTangentNormalToWorld(surface.NormalTangent, vertexNormal, tangentWorld, input.TangentWorld.w);
	const float2 motionVector = MotionVectors::Compute(input.Position.xy, input.PrevClipPosition);

	output = GBufferPacking::EncodeSurface(surface, material.AlphaMode, normalWorld * faceSign, tangentWorld * faceSign, motionVector, input.GpuSceneSlot);
}
