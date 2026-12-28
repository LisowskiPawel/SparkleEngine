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
	float3 ObjectPosition : POSITION;
	float2 Uv : TEXCOORD;
	float3 ObjectVertexNormal : NORMAL;
	float4 ObjectTangent : TANGENT;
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

	const SkinnedVertexAttributes bindVertex = {input.ObjectPosition, input.ObjectVertexNormal, input.ObjectTangent};
	const SkinnedVertexAttributes objectVertex = ApplySkinning(meshInstance, input.VertexId, bindVertex, RasterSkinInfluences, JointMatrices);
	const SkinnedVertexAttributes previousObjectVertex = ApplySkinning(meshInstance, input.VertexId, bindVertex, RasterSkinInfluences, PreviousJointMatrices);

	const float4 worldPosition = mul(float4(objectVertex.ObjectPosition, 1.0f), meshInstance.ObjectToWorldMatrix);
	const float4 previousWorldPosition = mul(float4(previousObjectVertex.ObjectPosition, 1.0f), meshInstance.PreviousObjectToWorldMatrix);
	const float4 clipPosition = mul(worldPosition, WorldToClipMatrix);

	// Rasterized samples are jittered for temporal reconstruction; the previous position stays unjittered because
	// motion vectors exclude jitter.
	output.SystemPosition = clipPosition + float4(CurrentNdcJitter * clipPosition.w, 0.0f, 0.0f);

	TransformVertexFrame(meshInstance, objectVertex.ObjectVertexNormal, objectVertex.ObjectTangent, output.WorldVertexNormal, output.WorldTangent);
	output.Uv = input.Uv;
	output.Color = input.Color;
	output.PreviousClipPosition = mul(previousWorldPosition, PreviousWorldToClipMatrix);
	output.WorldPosition = worldPosition.xyz;
	output.GpuSceneSlot = meshInstance.GpuSceneSlot;
}
