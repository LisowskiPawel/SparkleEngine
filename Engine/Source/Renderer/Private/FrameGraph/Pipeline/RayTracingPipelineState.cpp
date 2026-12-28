// The native ray-tracing pipeline and shader table of one shader composition in one shader generation.

#include "FrameGraph/Pipeline/RayTracingPipelineState.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "FrameGraph/Pipeline/LoadedShaders.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"

#include <algorithm>

RayTracingPipelineState::RayTracingPipelineState(DynamicRhi& dynamicRhi, const LoadedShaders& shaders, std::uint64_t generation, const RayTracingPipelineInitializer& initializer) :
	m_initializer(initializer)
{
	const bool bGetCapabilities = static_cast<bool>(dynamicRhi.GetCapabilities().RayTracing.bSupportsRayTracingPipeline);
	if (!bGetCapabilities)
	{
		throw Diagnostics::Error("The active backend does not support ray-tracing pipelines.");
	}

	CreatePipeline(dynamicRhi, shaders, generation);
	CreateShaderTable(dynamicRhi, generation);
}

RayTracingPipelineState::~RayTracingPipelineState() = default;

// Each shader is exported once, however many hit groups use it.
static std::vector<const ShaderRegistrationDesc*> CollectShaders(const RayTracingPipelineInitializer& initializer)
{
	std::vector<const ShaderRegistrationDesc*> shaders{initializer.RayGeneration};
	const auto addShader = [&shaders](const ShaderRegistrationDesc* shader)
	{
		const bool bNewShader = shader != nullptr && std::ranges::find(shaders, shader) == shaders.end();
		if (bNewShader)
		{
			shaders.push_back(shader);
		}
	};
	std::ranges::for_each(initializer.MissShaders, addShader);

	for (const RayTracingHitGroupInitializer& group : initializer.HitGroups)
	{
		addShader(group.ClosestHit);
		addShader(group.AnyHit);
	}

	return shaders;
}

void RayTracingPipelineState::CreatePipeline(DynamicRhi& dynamicRhi, const LoadedShaders& loadedShaders, std::uint64_t generation)
{
	const std::vector<const ShaderRegistrationDesc*> registrations = CollectShaders(m_initializer);

	// Export descriptors borrow these shader addresses through native pipeline creation.
	std::vector<ResolvedShader> shaders;
	const auto registrationCount = registrations.size();
	shaders.reserve(registrationCount);
	std::vector<RhiRayTracingShaderExportDesc> exports;
	for (const ShaderRegistrationDesc* registration : registrations)
	{
		auto resolved = loadedShaders.Resolve(*registration);
		shaders.push_back(std::move(resolved));
		exports.push_back({.Shader = &shaders.back(), .ExportName = registration->EntryPoint});
	}

	std::vector<RhiRayTracingHitGroupDesc> hitGroups;
	for (const RayTracingHitGroupInitializer& group : m_initializer.HitGroups)
	{
		const std::string_view anyHitExport = group.AnyHit != nullptr ? group.AnyHit->EntryPoint : std::string_view{};
		hitGroups.push_back({.ExportName = group.ExportName, .ClosestHitExport = group.ClosestHit->EntryPoint, .AnyHitExport = anyHitExport});
	}

	const ShaderRegistrationDesc& rayGeneration = *m_initializer.RayGeneration;
	const std::wstring debugName = Strings::ToWide(rayGeneration.ShaderName);
	const std::vector<ShaderParameterDesc> parameters = BuildShaderParameterLayout(rayGeneration);
	m_bindingLayout = dynamicRhi.CreateBindingLayout({.Parameters = parameters, .Shaders = shaders, .DebugName = debugName.c_str()});
	m_pipeline = dynamicRhi.CreateRayTracingPipeline(
		{.GlobalBindingLayout = m_bindingLayout.get(),
			.ShaderExports = exports,
			.HitGroups = hitGroups,
			.MaxPayloadSizeInBytes = rayGeneration.RayTracing.PayloadSizeInBytes,
			.MaxAttributeSizeInBytes = rayGeneration.RayTracing.AttributeSizeInBytes,
			.MaxRecursionDepth = rayGeneration.RayTracing.MinimumRecursionDepth,
			.Generation = generation,
			.DebugName = debugName.c_str()});
}

void RayTracingPipelineState::CreateShaderTable(DynamicRhi& dynamicRhi, std::uint64_t generation)
{
	const std::string_view rayGenerationExports[]{m_initializer.RayGeneration->EntryPoint};
	std::vector<std::string_view> missExports;
	for (const ShaderRegistrationDesc* miss : m_initializer.MissShaders)
	{
		missExports.push_back(miss->EntryPoint);
	}

	std::vector<std::string_view> hitGroupExports;
	for (const RayTracingHitGroupInitializer& group : m_initializer.HitGroups)
	{
		hitGroupExports.push_back(group.ExportName);
	}

	const std::wstring debugName = Strings::ToWide(m_initializer.RayGeneration->ShaderName);
	m_shaderTable = dynamicRhi.GetRayTracingService().CreateRayTracingShaderTable(
		{.Pipeline = m_pipeline.get(),
			.RayGenerationExports = rayGenerationExports,
			.MissExports = missExports,
			.HitGroupExports = hitGroupExports,
			.Generation = generation,
			.DebugName = debugName.c_str()});
}
