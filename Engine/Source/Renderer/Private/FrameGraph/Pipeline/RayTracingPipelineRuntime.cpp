#include "FrameGraph/Pipeline/RayTracingPipelineRuntime.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "FrameGraph/Pipeline/PipelineMaterialization.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Pipeline/RhiPipelineService.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Shaders/ShaderParameterLayoutBuilder.h"

#include <algorithm>

// Each shader is exported once, however many hit groups use it.
static std::vector<const ShaderRegistrationDesc*> CollectShaders(const RayTracingPipelineComposition& composition)
{
	std::vector<const ShaderRegistrationDesc*> shaders;
	const auto select = [&shaders](ShaderTypeId type)
	{
		const ShaderRegistrationDesc* registration = &GlobalShaderRegistry::RequireById(type);
		if (std::ranges::find(shaders, registration) == shaders.end())
		{
			shaders.push_back(registration);
		}
	};
	select(composition.GetRayGeneration());
	std::ranges::for_each(composition.GetMissShaders(), select);
	for (const RayTracingHitGroupComposition& group : composition.GetHitGroups())
	{
		select(group.ClosestHit);
		if (group.AnyHit != 0)
		{
			select(group.AnyHit);
		}
	}
	return shaders;
}

RayTracingPipelineRuntime::RayTracingPipelineRuntime(
	RenderHardwareInterface& renderHardwareInterface,
	const GlobalShaderMap& map,
	const CookedShaderLibrary& library,
	ShaderTarget target,
	std::uint64_t generation,
	const RayTracingPipelineComposition& composition)
{
	if (!renderHardwareInterface.GetCapabilities().RayTracing.bSupportsRayTracingPipeline)
	{
		throw Diagnostics::Error("The active backend does not support ray-tracing pipelines.");
	}
	CreatePipeline(renderHardwareInterface, map, library, target, generation, composition);
	CreateShaderTable(renderHardwareInterface, generation, composition);
}

void RayTracingPipelineRuntime::CreatePipeline(
	RenderHardwareInterface& renderHardwareInterface,
	const GlobalShaderMap& map,
	const CookedShaderLibrary& library,
	ShaderTarget target,
	std::uint64_t generation,
	const RayTracingPipelineComposition& composition)
{
	const std::vector<const ShaderRegistrationDesc*> registrations = CollectShaders(composition);
	// Export descriptors borrow these shader addresses through native pipeline creation.
	std::vector<ResolvedShader> shaders;
	shaders.reserve(registrations.size());
	std::vector<RhiRayTracingShaderExportDesc> exports;
	for (const ShaderRegistrationDesc* registration : registrations)
	{
		shaders.push_back(PipelineMaterialization::ResolveShader(renderHardwareInterface, map, library, *registration, target));
		exports.push_back({.Shader = &shaders.back(), .ExportName = registration->EntryPoint});
	}

	std::vector<RhiRayTracingHitGroupDesc> hitGroups;
	for (const RayTracingHitGroupComposition& group : composition.GetHitGroups())
	{
		hitGroups.push_back(
			{
				.ExportName = group.ExportName,
				.ClosestHitExport = GlobalShaderRegistry::RequireById(group.ClosestHit).EntryPoint,
				.AnyHitExport = group.AnyHit != 0 ? GlobalShaderRegistry::RequireById(group.AnyHit).EntryPoint : std::string_view{}
			});
	}

	const ShaderRegistrationDesc& rayGeneration = *registrations.front();
	const std::wstring debugName = Strings::ToWide(rayGeneration.ShaderName);
	m_parameterLayout = BuildShaderParameterLayout(rayGeneration);
	m_bindingLayout = PipelineMaterialization::CreateBindingLayout(renderHardwareInterface, m_parameterLayout, shaders, false, debugName.c_str());
	m_pipeline = renderHardwareInterface.GetPipelineService().CreateRayTracingPipeline(
		RayTracingPipelineDesc{
			.GlobalBindingLayout = m_bindingLayout.get(),
			.ShaderExports = exports,
			.HitGroups = hitGroups,
			.MaxPayloadSizeInBytes = rayGeneration.RayTracing.PayloadSizeInBytes,
			.MaxAttributeSizeInBytes = rayGeneration.RayTracing.AttributeSizeInBytes,
			.MaxRecursionDepth = rayGeneration.RayTracing.MinimumRecursionDepth,
			.Generation = generation,
			.DebugName = debugName.c_str()
		});
}

void RayTracingPipelineRuntime::CreateShaderTable(RenderHardwareInterface& renderHardwareInterface, std::uint64_t generation, const RayTracingPipelineComposition& composition)
{
	const ShaderRegistrationDesc& rayGeneration = GlobalShaderRegistry::RequireById(composition.GetRayGeneration());
	const std::string_view rayGenerationExports[]{rayGeneration.EntryPoint};
	std::vector<std::string_view> missExports;
	for (const ShaderTypeId miss : composition.GetMissShaders())
	{
		missExports.push_back(GlobalShaderRegistry::RequireById(miss).EntryPoint);
	}
	std::vector<std::string_view> hitGroupExports;
	for (const RayTracingHitGroupComposition& group : composition.GetHitGroups())
	{
		hitGroupExports.push_back(group.ExportName);
	}

	const std::wstring debugName = Strings::ToWide(rayGeneration.ShaderName);
	m_shaderTable = renderHardwareInterface.GetRayTracingService().CreateRayTracingShaderTable(
		RayTracingShaderTableDesc{
			.Pipeline = m_pipeline.get(),
			.RayGenerationExports = rayGenerationExports,
			.MissExports = missExports,
			.HitGroupExports = hitGroupExports,
			.Generation = generation,
			.DebugName = debugName.c_str()
		});
}
