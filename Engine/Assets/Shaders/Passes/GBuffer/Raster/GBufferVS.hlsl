#include "/Engine/Resources/ViewTemporalUniformData.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

#include "/Engine/Geometry/VertexInput.hlsli"
#include "/Engine/Geometry/VertexOutput.hlsli"
#include "/Engine/Geometry/Transforms.hlsli"
#include "/Engine/Geometry/Basis.hlsli"
#include "/Engine/Geometry/Skinning.hlsli"

void main(in VS::Input Input, out VS::Output Output)
{
	const uint packedInstanceId = FirstInstance + Input.InstanceId;
	const uint instanceSlot = MeshInstanceSlots[packedInstanceId];
	const MeshInstanceData meshInstance = MeshInstances[instanceSlot];
	const float4x4 worldMatrix = meshInstance.WorldMatrix;
	const float4x4 previousWorldMatrix = meshInstance.PreviousWorldMatrix;
	const float3x3 worldInverseTranspose = transpose((float3x3) meshInstance.WorldInverseMatrix);

	const SkinnedVertexAttributes bindVertex = {Input.Position, Input.Normal, Input.Tangent.xyz};
	const SkinnedVertexAttributes localVertex = ApplySkinning(meshInstance, Input.VertexId, bindVertex, JointMatrices);
	const SkinnedVertexAttributes previousLocalVertex = ApplySkinning(meshInstance, Input.VertexId, bindVertex, PreviousJointMatrices);

	const float4 positionWorld = mul(float4(localVertex.Position, 1.0f), worldMatrix);
	const float4 previousPositionWorld = mul(float4(previousLocalVertex.Position, 1.0f), previousWorldMatrix);
	const float3 normalWorld = normalize(mul(localVertex.Normal, worldInverseTranspose));
	const float3 transformedTangent = mul(localVertex.Tangent, (float3x3) worldMatrix);
	const float3 tangentWorld = OrthonormalizeTangent(transformedTangent, normalWorld);

	const float4 positionClip = PositionWorldToClip(positionWorld);
	const float4 previousClipPosition = mul(previousPositionWorld, PreviousWorldToClipMatrix);
	const float4 jitteredPositionClip = ApplyTemporalJitterClipOffset(positionClip, CurrentJitterNdc);

	// Rasterize jittered samples for DLSS/DLAA, but keep motion-vector inputs unjittered.
	Output.Position = jitteredPositionClip;
	Output.NormalWorld = normalWorld;
	Output.TangentWorld = float4(tangentWorld, Input.Tangent.w);
	Output.TexCoord = Input.TexCoord;
	Output.PrevClipPosition = previousClipPosition;
	Output.GpuSceneSlot = meshInstance.GpuSceneSlot;
}
