#include "/Engine/Resources/ViewUniformData.hlsli"

#include "/Engine/Geometry/PixelInput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"
#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"

struct GBufferOutput
{
	float4 BaseColor : SV_Target0;
	float4 WorldNormal : SV_Target1;
	float4 WorldTangent : SV_Target2;
	float4 Material : SV_Target3;
	float4 Emissive : SV_Target4;
	float4 Subsurface : SV_Target5;
	float2 MotionVector : SV_Target6;
	uint InstanceIdentity : SV_Target7;
};

void main(in PS::Input input, out GBufferOutput output)
{
	PS::PrepareInput(input);

	const MaterialShaderData material = SceneMaterials[MaterialSlot];
	const MaterialSurfaceSample surface = RasterMaterial::Sample(material, input.TexCoord);
	const float3 normalWorld = RasterMaterial::ComputeWorldNormal(input, surface.NormalTangent);

	output.BaseColor = GBufferPacking::PackBaseColor(surface.BaseColor.rgb, surface.BaseColor.a, material.AlphaMode);
	output.WorldNormal = GBufferPacking::PackWorldNormal(normalWorld);
	const float3 worldTangent = OrthonormalizeTangent(input.TangentWorld.xyz, input.NormalWorld);
	output.WorldTangent = GBufferPacking::PackWorldTangent(input.bIsFrontFace ? worldTangent : -worldTangent);
	output.Material = GBufferPacking::PackMaterial(surface.Metallic, surface.Roughness, surface.AmbientOcclusion, saturate(material.F0));
	output.Emissive = GBufferPacking::PackEmissive(surface.Emissive);
	output.Subsurface = GBufferPacking::PackSubsurface(surface.SubsurfaceColor, surface.SubsurfaceStrength);

	output.InstanceIdentity = GBufferWriteInstanceIdentity != 0u ? input.GpuSceneSlot + 1u : 0u;
	output.MotionVector = MotionVectors::ComputeRaster(input.Position.xy, input.PrevClipPosition, ViewportSize);
}
