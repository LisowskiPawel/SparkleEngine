// What every shader that traces the scene and its materials shares: the device features it needs, and the miss and hit shaders of its pipeline.

#include "Passes/RayTracing/RayTracingMaterialPipeline.h"

#include "RHI/Public/Shaders/GlobalShader.h"

class RayTracingMaterialMiss final : public GlobalShader<RayTracingMaterialMiss>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kSceneTracingShaderFeatures;
};

class RayTracingMaterialClosestHit final : public GlobalShader<RayTracingMaterialClosestHit>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kSceneTracingShaderFeatures;
};

class RayTracingMaterialAnyHit final : public GlobalShader<RayTracingMaterialAnyHit>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kSceneTracingShaderFeatures;
};

IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialMiss, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialMiss", Miss);
IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialClosestHit, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialClosestHit", ClosestHit);
IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialAnyHit, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialAnyHit", AnyHit);

RayTracingPipelineInitializer MakeRayTracingMaterialPipeline(const ShaderRegistrationDesc& rayGeneration)
{
	const ShaderRegistrationDesc* const closestHit = &GlobalShader<RayTracingMaterialClosestHit>::GetRegistration();
	const ShaderRegistrationDesc* const anyHit = &GlobalShader<RayTracingMaterialAnyHit>::GetRegistration();

	// The order matches RayTracingMaterialHitGroup, selected during TLAS preparation.
	RayTracingPipelineInitializer rayTracingMaterialPipeline = {
		.RayGeneration = &rayGeneration,
		.MissShaders = {&GlobalShader<RayTracingMaterialMiss>::GetRegistration()},
		.HitGroups = {
			{.ExportName = "RayTracingMaterialOpaqueHitGroup", .ClosestHit = closestHit},
			{.ExportName = "RayTracingMaterialAlphaTestedHitGroup", .ClosestHit = closestHit, .AnyHit = anyHit}}};
	return rayTracingMaterialPipeline;
}
