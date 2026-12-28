// Writes the material guides that let DLSS Ray Reconstruction tell lighting noise from surface detail.

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"

Texture2D IndirectSpecular;
RWTexture2D<float4> DiffuseAlbedoGuide;
RWTexture2D<float4> SpecularAlbedoGuide;
RWTexture2D<float> SpecularHitDistanceGuide;

// The specular reflectance integrated over the hemisphere: "Ray Tracing Gems", chapter 32, in the form the DLSS Ray
// Reconstruction programming guide gives. `alpha` is the squared roughness.
float3 EnvBRDFApprox2(float3 specularColor, float alpha, float NoV)
{
	const float4 X = float4(1.0f, NoV, NoV * NoV, NoV * NoV * NoV);
	const float4 Y = float4(1.0f, alpha, alpha * alpha, alpha * alpha * alpha);
	const float2x2 M1 = float2x2(0.99044f, -1.28514f, 1.29678f, -0.755907f);
	const float3x3 M2 = float3x3(1.0f, 2.92338f, 59.4188f, 20.3225f, -27.0302f, 222.592f, 121.563f, 626.13f, 316.627f);
	const float2x2 M3 = float2x2(0.0365463f, 3.32707f, 9.0632f, -9.04756f);
	const float3x3 M4 = float3x3(1.0f, 3.59685f, -1.36772f, 9.04401f, -16.3174f, 9.22949f, 5.56589f, 19.7886f, -20.2123f);

	const float bias = dot(mul(M1, X.xy), Y.xy) * rcp(dot(mul(M2, X.xyw), Y.xyw));
	const float scale = dot(mul(M3, X.xy), Y.xy) * rcp(dot(mul(M4, X.xzw), Y.xyw));

	// Materials darker than two percent reflect no light at grazing angles either.
	const float visibleBias = bias * saturate(specularColor.g * 50.0f);
	const float3 envBRDFApprox2 = specularColor * max(0.0f, scale) + max(0.0f, visibleBias);
	return envBRDFApprox2;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	// Sky pixels keep these values, which the DLSS Ray Reconstruction integration guide of August 2026 gives in its
	// sections 3.4.1, 3.4.2 and 3.4.9. A diffuse albedo of zero leaves a fine grid in the denoised image.
	const float3 defaultDiffuseAlbedo = 0.5f;
	float3 diffuseAlbedo = defaultDiffuseAlbedo;
	float3 specularAlbedo = 0.0f;
	float specularHitDistance = 65504.0f;

	const float sceneDepth = LoadSceneDepth(pixelCoord);
	if (!SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ))
	{
		const float4 baseColor = GBufferBaseColor[pixelCoord];
		const float4 worldPixelNormalRoughness = GBufferWorldPixelNormal[pixelCoord];
		const float4 materialSample = GBufferMaterial[pixelCoord];
		const SurfaceMaterial material = DecodeGBufferMaterial(baseColor, worldPixelNormalRoughness, materialSample, 0.0f.xxxx);
		const float3 worldViewDirection = -ComputeWorldPixelRayDirection(pixelCoord);
		const float3 worldPixelNormal = DecodeGBufferWorldPixelNormal(worldPixelNormalRoughness, worldViewDirection);
		const float NoV = abs(dot(worldPixelNormal, worldViewDirection));
		const float roughness = material.Roughness;

		// Metal hands on its base color too, or the denoiser takes the pattern of the metal for noise (vk_gltf_renderer,
		// gltf_pathtrace.slang, guideAlbedo). Clear glass shows its surroundings, as the sky does, and gets its default.
		const float clearGlassShare = (1.0f - material.Metallic) * material.Transmission;
		diffuseAlbedo = lerp(material.BaseColor, defaultDiffuseAlbedo, clearGlassShare);
		const float3 specularF0 = material.SpecularF0();
		const float3 reflectance = EnvBRDFApprox2(specularF0, roughness * roughness, NoV);

		// What a solid refracts reaches the pixel as specular light too (RTXPT, StandardBSDF.hlsli, estimateSpecDiffBSDF).
		specularAlbedo = reflectance + (1.0f - reflectance) * material.SpecularTransmissionAlbedo();
		specularHitDistance = IndirectSpecular[pixelCoord].a;
	}

	DiffuseAlbedoGuide[pixelCoord] = float4(diffuseAlbedo, 1.0f);
	SpecularAlbedoGuide[pixelCoord] = float4(specularAlbedo, 1.0f);
	SpecularHitDistanceGuide[pixelCoord] = specularHitDistance;
}
