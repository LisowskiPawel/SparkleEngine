#include "FrameGraph/Pipeline/RayTracingPipelineComposition.h"

#include "Core/Public/Diagnostics/Error.h"

#include <format>
#include <unordered_map>

static const ShaderRegistrationDesc& RequireShader(ShaderTypeId type, ShaderStage stage, std::unordered_map<std::string, ShaderTypeId>& exports)
{
	const ShaderRegistrationDesc& registration = GlobalShaderRegistry::RequireById(type);
	if (registration.Stage != stage)
	{
		throw Diagnostics::Error(std::format("Ray-tracing composition uses shader '{}' in the wrong stage.", registration.ShaderName));
	}
	if (exports.emplace(registration.EntryPoint, type).first->second != type)
	{
		throw Diagnostics::Error(std::format("Ray-tracing composition exports '{}' from more than one shader.", registration.EntryPoint));
	}
	return registration;
}

RayTracingPipelineComposition::RayTracingPipelineComposition(ShaderTypeId rayGeneration, std::vector<ShaderTypeId> missShaders, std::vector<RayTracingHitGroupComposition> hitGroups) :
	m_rayGeneration(rayGeneration),
	m_missShaders(std::move(missShaders)),
	m_hitGroups(std::move(hitGroups))
{
	std::unordered_map<std::string, ShaderTypeId> exports;
	const RayTracingShaderMetadata& metadata = RequireShader(m_rayGeneration, ShaderStage::RayGeneration, exports).RayTracing;
	if (metadata.PayloadSizeInBytes == 0 || metadata.AttributeSizeInBytes == 0 || metadata.MinimumRecursionDepth == 0)
	{
		throw Diagnostics::Error("Ray-tracing composition has an incomplete payload, attribute, or recursion contract.");
	}
	for (const ShaderTypeId miss : m_missShaders)
	{
		RequireShader(miss, ShaderStage::Miss, exports);
	}
	for (const RayTracingHitGroupComposition& group : m_hitGroups)
	{
		RequireShader(group.ClosestHit, ShaderStage::ClosestHit, exports);
		if (group.AnyHit != 0)
		{
			RequireShader(group.AnyHit, ShaderStage::AnyHit, exports);
		}
	}
	for (const RayTracingHitGroupComposition& group : m_hitGroups)
	{
		if (group.ExportName.empty() || !exports.emplace(group.ExportName, 0).second)
		{
			throw Diagnostics::Error(std::format("Ray-tracing hit group '{}' has an empty or duplicate export name.", group.ExportName));
		}
	}
}
