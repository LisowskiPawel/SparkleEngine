#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"

#include <cstddef>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct RayTracingHitGroupComposition final
{
	std::string ExportName;
	ShaderTypeId ClosestHit = 0;
	ShaderTypeId AnyHit = 0;

	bool operator==(const RayTracingHitGroupComposition&) const noexcept = default;

	template <typename TClosestHit, typename TAnyHit = void> static RayTracingHitGroupComposition Triangles(std::string exportName)
	{
		RayTracingHitGroupComposition result;
		result.ExportName = std::move(exportName);
		result.ClosestHit = GlobalShader<TClosestHit>::GetRegistration().TypeId;
		if constexpr (!std::is_void_v<TAnyHit>)
		{
			result.AnyHit = GlobalShader<TAnyHit>::GetRegistration().TypeId;
		}
		return result;
	}

};

class RayTracingPipelineComposition final
{
public:
	RayTracingPipelineComposition(const RayTracingPipelineComposition&) = default;

	RayTracingPipelineComposition& operator=(const RayTracingPipelineComposition&) = default;
	RayTracingPipelineComposition(RayTracingPipelineComposition&&) noexcept = default;
	RayTracingPipelineComposition& operator=(RayTracingPipelineComposition&&) noexcept = default;

	template <typename TRayGeneration>
	static RayTracingPipelineComposition Create(std::vector<ShaderTypeId> missShaders, std::vector<RayTracingHitGroupComposition> hitGroups)
	{
		return RayTracingPipelineComposition(GlobalShader<TRayGeneration>::GetRegistration().TypeId, std::move(missShaders), std::move(hitGroups));
	}

	template <typename TShader> static ShaderTypeId Shader() { return GlobalShader<TShader>::GetRegistration().TypeId; }

	ShaderTypeId GetRayGeneration() const noexcept { return m_rayGeneration; }

	std::span<const ShaderTypeId> GetMissShaders() const noexcept { return m_missShaders; }

	std::span<const RayTracingHitGroupComposition> GetHitGroups() const noexcept { return m_hitGroups; }

	bool operator==(const RayTracingPipelineComposition&) const noexcept = default;

private:
	RayTracingPipelineComposition(ShaderTypeId rayGeneration, std::vector<ShaderTypeId> missShaders, std::vector<RayTracingHitGroupComposition> hitGroups);

	ShaderTypeId m_rayGeneration = 0;
	std::vector<ShaderTypeId> m_missShaders;
	std::vector<RayTracingHitGroupComposition> m_hitGroups;
};
