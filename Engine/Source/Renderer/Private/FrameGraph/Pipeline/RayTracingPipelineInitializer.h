#pragma once

#include "RHI/Public/Shaders/GlobalShader.h"

#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct RayTracingHitGroupInitializer final
{
	std::string ExportName;
	ShaderTypeId ClosestHit = 0;
	ShaderTypeId AnyHit = 0;

	bool operator==(const RayTracingHitGroupInitializer&) const noexcept = default;

	template <typename TClosestHit, typename TAnyHit = void> static RayTracingHitGroupInitializer Triangles(std::string exportName)
	{
		RayTracingHitGroupInitializer result;
		result.ExportName = std::move(exportName);
		result.ClosestHit = GlobalShader<TClosestHit>::GetRegistration().TypeId;
		if constexpr (!std::is_void_v<TAnyHit>)
		{
			result.AnyHit = GlobalShader<TAnyHit>::GetRegistration().TypeId;
		}
		return result;
	}
};

class RayTracingPipelineInitializer final
{
public:
	RayTracingPipelineInitializer(const RayTracingPipelineInitializer&) = default;

	RayTracingPipelineInitializer& operator=(const RayTracingPipelineInitializer&) = default;
	RayTracingPipelineInitializer(RayTracingPipelineInitializer&&) noexcept = default;
	RayTracingPipelineInitializer& operator=(RayTracingPipelineInitializer&&) noexcept = default;

	template <typename TRayGeneration>
	static RayTracingPipelineInitializer Create(std::vector<ShaderTypeId> missShaders, std::vector<RayTracingHitGroupInitializer> hitGroups)
	{
		return RayTracingPipelineInitializer(GlobalShader<TRayGeneration>::GetRegistration().TypeId, std::move(missShaders), std::move(hitGroups));
	}

	template <typename TShader> static ShaderTypeId Shader() { return GlobalShader<TShader>::GetRegistration().TypeId; }

	ShaderTypeId GetRayGeneration() const noexcept { return m_rayGeneration; }

	std::span<const ShaderTypeId> GetMissShaders() const noexcept { return m_missShaders; }

	std::span<const RayTracingHitGroupInitializer> GetHitGroups() const noexcept { return m_hitGroups; }

	bool operator==(const RayTracingPipelineInitializer&) const noexcept = default;

private:
	RayTracingPipelineInitializer(ShaderTypeId rayGeneration, std::vector<ShaderTypeId> missShaders, std::vector<RayTracingHitGroupInitializer> hitGroups);

	ShaderTypeId m_rayGeneration = 0;
	std::vector<ShaderTypeId> m_missShaders;
	std::vector<RayTracingHitGroupInitializer> m_hitGroups;
};
