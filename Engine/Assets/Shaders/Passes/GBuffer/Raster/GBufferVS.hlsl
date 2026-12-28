// Places a mesh vertex for the G-buffer and transparent draws, including the previous position for motion vectors.

#include "/Engine/Geometry/Skinning.hlsli"
#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"
#include "/Engine/Resources/ViewCameraUniformData.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"

// This draw indexes one mesh. The transparent pixel shader indexes the whole scene for its ray hits.
StructuredBuffer<VertexSkinInfluenceData> RasterSkinInfluences;

struct GBufferVertexInput
{
	float3 Position : POSITION;
	float2 TexCoord : TEXCOORD;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float4 Color : COLOR;
	uint VertexId : SV_VertexID;
	uint InstanceId : SV_InstanceID;
};

// SV_VertexID and SV_InstanceID count from the draw's base vertex and first instance on Vulkan but from zero on
// D3D12, so every draw passes zero for both and the instance offset arrives as FirstInstance.
void main(in GBufferVertexInput input, out GBufferVertexOutput output)
{
	const uint gpuSceneSlot = MeshInstanceSlots[FirstInstance + input.InstanceId];
	const MeshInstanceData meshInstance = MeshInstances[gpuSceneSlot];

	const SkinnedVertexAttributes bindVertex = {input.Position, input.Normal, input.Tangent.xyz};
	const SkinnedVertexAttributes localVertex = ApplySkinning(meshInstance, input.VertexId, bindVertex, RasterSkinInfluences, JointMatrices);
	const SkinnedVertexAttributes previousLocalVertex = ApplySkinning(meshInstance, input.VertexId, bindVertex, RasterSkinInfluences, PreviousJointMatrices);

	const float4 positionWorld = mul(float4(localVertex.Position, 1.0f), meshInstance.WorldMatrix);
	const float4 previousPositionWorld = mul(float4(previousLocalVertex.Position, 1.0f), meshInstance.PreviousWorldMatrix);
	const float4 positionClip = mul(positionWorld, ViewProjMTX);

	// Rasterized samples are jittered for temporal reconstruction; the previous position stays unjittered because
	// motion vectors exclude jitter.
	output.Position = positionClip + float4(CurrentJitterNdc * positionClip.w, 0.0f, 0.0f);

	// The tangent frame is interpolated as it is and normalized per pixel, as MikkTSpace asks and ray hits do.
	output.WorldVertexNormal = mul((float3x3) meshInstance.WorldInverseMatrix, localVertex.Normal);
	const float tangentSign = TransformTangentSign(input.Tangent.w, meshInstance);
	const float3 tangentWorld = mul(localVertex.Tangent, (float3x3) meshInstance.WorldMatrix);
	output.WorldTangent = float4(tangentWorld, tangentSign);

	output.TexCoord = input.TexCoord;
	output.Color = input.Color;
	output.PrevClipPosition = mul(previousPositionWorld, PreviousWorldToClipMatrix);
	output.PositionWorld = positionWorld.xyz;
	output.GpuSceneSlot = meshInstance.GpuSceneSlot;
}
