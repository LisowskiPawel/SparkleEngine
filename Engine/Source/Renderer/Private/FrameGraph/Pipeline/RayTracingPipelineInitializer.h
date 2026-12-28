// Names the shaders of one ray-tracing pipeline: its ray generation shader, miss shaders and hit groups.

#pragma once

#include <string_view>
#include <vector>

struct ShaderRegistrationDesc;

struct RayTracingHitGroupInitializer final
{
	std::string_view ExportName;
	const ShaderRegistrationDesc* ClosestHit = nullptr;
	// Null when the group's geometry is opaque.
	const ShaderRegistrationDesc* AnyHit = nullptr;

	bool operator==(const RayTracingHitGroupInitializer&) const noexcept = default;
};

struct RayTracingPipelineInitializer final
{
	const ShaderRegistrationDesc* RayGeneration = nullptr;
	std::vector<const ShaderRegistrationDesc*> MissShaders;
	std::vector<RayTracingHitGroupInitializer> HitGroups;

	bool operator==(const RayTracingPipelineInitializer&) const noexcept = default;
};
