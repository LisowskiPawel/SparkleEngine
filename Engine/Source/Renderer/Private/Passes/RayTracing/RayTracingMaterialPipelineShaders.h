#pragma once

#include "RHI/Public/Shaders/Authoring/GlobalShader.h"
#include "Passes/RayTracing/RayTracingShaderFeatureFlags.h"

class RayTracingMaterialMiss final : public GlobalShader<RayTracingMaterialMiss>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = RayTracingShaderFeatureFlags::SceneBindings;
};

class RayTracingMaterialClosestHit final : public GlobalShader<RayTracingMaterialClosestHit>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = RayTracingShaderFeatureFlags::SceneBindings;
};

class RayTracingMaterialAnyHit final : public GlobalShader<RayTracingMaterialAnyHit>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = RayTracingShaderFeatureFlags::SceneBindings;
};
