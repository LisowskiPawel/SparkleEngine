// The pipelines the frame's passes run with, created on first use from the cooked shaders and replaced as a whole when shaders reload.

#include "FrameGraph/Pipeline/PipelineStateCache.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "FrameGraph/Pipeline/LoadedShaders.h"
#include "FrameGraph/Pipeline/RayTracingPipelineState.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"

#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <unordered_map>

struct ComputePipeline final
{
	std::unique_ptr<RhiBindingLayout> BindingLayout;
	std::unique_ptr<RhiPipeline> Pipeline;
};

struct RasterPipelineVariant final
{
	// Fixed-function state and attachment formats, without shaders and layout.
	RhiGraphicsPipelineDesc State;
	std::unique_ptr<RhiPipeline> Pipeline;
};

// The pipelines of one pair of shaders, one for each state they draw with.
struct RasterPipelines final
{
	std::array<ResolvedShader, 2> Shaders;
	std::unique_ptr<RhiBindingLayout> BindingLayout;
	std::vector<RasterPipelineVariant> Variants;
	std::string_view Name;
};

static std::unique_ptr<ComputePipeline> CreateComputePipeline(DynamicRhi& dynamicRhi, const LoadedShaders& shaders, const ShaderRegistrationDesc& registration)
{
	const ResolvedShader shader = shaders.Resolve(registration);
	const std::wstring name = Strings::ToWide(registration.ShaderName);
	const std::vector<ShaderParameterDesc> parameters = BuildShaderParameterLayout(registration);
	auto compute = std::make_unique<ComputePipeline>();
	compute->BindingLayout = dynamicRhi.CreateBindingLayout({.Parameters = parameters, .Shaders = std::span(&shader, 1), .DebugName = name.c_str()});
	compute->Pipeline = dynamicRhi.CreateComputePipeline({.BindingLayout = compute->BindingLayout.get(), .ComputeShader = &shader, .DebugName = name.c_str()});
	return compute;
}

static std::unique_ptr<RasterPipelines> CreateRasterPipelines(DynamicRhi& dynamicRhi, const LoadedShaders& shaders, const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel)
{
	const ShaderRegistrationDesc* registrations[]{&vertex, &pixel};
	const std::wstring name = Strings::ToWide(vertex.ShaderName);
	const std::vector<ShaderParameterDesc> parameters = BuildShaderPipelineParameterLayout(registrations);
	auto raster = std::make_unique<RasterPipelines>();
	raster->Name = vertex.ShaderName;
	raster->Shaders = {shaders.Resolve(vertex), shaders.Resolve(pixel)};
	raster->BindingLayout = dynamicRhi.CreateBindingLayout({.Parameters = parameters, .Shaders = raster->Shaders, .bAllowInputAssemblerInputLayout = true, .DebugName = name.c_str()});
	return raster;
}

static const RhiPipeline& AddRasterVariant(DynamicRhi& dynamicRhi, RasterPipelines& raster, const RhiGraphicsPipelineDesc& state)
{
	const auto variantCount = raster.Variants.size();
	const std::wstring debugName = Strings::ToWide(raster.Name) + L"_GraphicsVariant_" + std::to_wstring(variantCount);
	RhiGraphicsPipelineDesc desc = state;
	desc.BindingLayout = raster.BindingLayout.get();
	desc.VertexShader = &raster.Shaders[0];
	desc.PixelShader = &raster.Shaders[1];
	desc.DebugName = debugName.c_str();
	auto pipeline = dynamicRhi.CreateGraphicsPipeline(desc);
	auto& addRasterVariant = *raster.Variants.emplace_back(state, std::move(pipeline)).Pipeline;
	return addRasterVariant;
}

// Every pipeline made from one load of the cooked shaders.
class ShaderGeneration final
{
public:
	ShaderGeneration(DynamicRhi& dynamicRhi, std::uint64_t number) :
		m_dynamicRhi(dynamicRhi),
		m_shaders(dynamicRhi.GetCapabilities()),
		m_number(number)
	{
	}

	std::uint64_t GetNumber() const noexcept { return m_number; }

	PipelineState GetOrCreateCompute(const ShaderRegistrationDesc& shader)
	{
		std::unique_ptr<ComputePipeline>& compute = m_compute[shader.TypeId];
		const bool bHasCompute = static_cast<bool>(compute);
		if (!bHasCompute)
		{
			compute = CreateComputePipeline(m_dynamicRhi, m_shaders, shader);
		}

		PipelineState orCreateCompute = {*compute->BindingLayout, *compute->Pipeline};
		return orCreateCompute;
	}

	PipelineState GetOrCreateGraphics(const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel, const RhiGraphicsPipelineDesc& state)
	{
		std::unique_ptr<RasterPipelines>& raster = m_raster[{vertex.TypeId, pixel.TypeId}];
		const bool bHasRaster = static_cast<bool>(raster);
		if (!bHasRaster)
		{
			raster = CreateRasterPipelines(m_dynamicRhi, m_shaders, vertex, pixel);
		}

		const auto variant = std::ranges::find(raster->Variants, state, &RasterPipelineVariant::State);
		const RhiPipeline& pipeline = variant != raster->Variants.end() ? *variant->Pipeline : AddRasterVariant(m_dynamicRhi, *raster, state);
		PipelineState orCreateGraphics = {*raster->BindingLayout, pipeline};
		return orCreateGraphics;
	}

	const RayTracingPipelineState& GetOrCreateRayTracing(const RayTracingPipelineInitializer& initializer)
	{
		const auto existing = std::ranges::find_if(
			m_rayTracing,
			[&initializer](const auto& pipeline)
			{
				const bool bMatches = pipeline->GetInitializer() == initializer;
				return bMatches;
			});
		const bool bFoundExisting = existing != m_rayTracing.end();
		if (bFoundExisting)
		{
			return **existing;
		}

		auto pipeline = std::make_unique<RayTracingPipelineState>(m_dynamicRhi, m_shaders, m_number, initializer);
		auto& orCreateRayTracing = *m_rayTracing.emplace_back(std::move(pipeline));
		return orCreateRayTracing;
	}

	void CreatePipelinesOf(const ShaderGeneration& other)
	{
		for (const auto& [type, compute] : other.m_compute)
		{
			const auto& registration = GlobalShaderRegistry::RequireById(type);
			GetOrCreateCompute(registration);
		}

		for (const auto& [types, raster] : other.m_raster)
		{
			const ShaderRegistrationDesc& vertex = GlobalShaderRegistry::RequireById(types.first);
			const ShaderRegistrationDesc& pixel = GlobalShaderRegistry::RequireById(types.second);
			for (const RasterPipelineVariant& variant : raster->Variants)
			{
				GetOrCreateGraphics(vertex, pixel, variant.State);
			}
		}

		for (const auto& pipeline : other.m_rayTracing)
		{
			const auto& initializer = pipeline->GetInitializer();
			GetOrCreateRayTracing(initializer);
		}
	}

private:
	DynamicRhi& m_dynamicRhi;
	LoadedShaders m_shaders;
	std::uint64_t m_number;
	std::unordered_map<ShaderTypeId, std::unique_ptr<ComputePipeline>> m_compute;
	std::map<std::pair<ShaderTypeId, ShaderTypeId>, std::unique_ptr<RasterPipelines>> m_raster;
	std::vector<std::unique_ptr<RayTracingPipelineState>> m_rayTracing;
};

PipelineStateCache::PipelineStateCache(RhiDeviceResources& deviceResources) :
	m_deviceResources(deviceResources),
	m_activeGeneration(std::make_unique<ShaderGeneration>(deviceResources.GetDynamicRhi(), 1))
{
}

PipelineStateCache::~PipelineStateCache() noexcept = default;

PipelineState PipelineStateCache::GetOrCreateComputePipeline(const ShaderRegistrationDesc& shader)
{
	auto orCreateComputePipeline = m_activeGeneration->GetOrCreateCompute(shader);
	return orCreateComputePipeline;
}

PipelineState PipelineStateCache::GetOrCreateGraphicsPipeline(const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel, const RhiGraphicsPipelineDesc& state)
{
	auto orCreateGraphicsPipeline = m_activeGeneration->GetOrCreateGraphics(vertex, pixel, state);
	return orCreateGraphicsPipeline;
}

const RayTracingPipelineState& PipelineStateCache::GetOrCreateRayTracingPipeline(const RayTracingPipelineInitializer& initializer)
{
	auto& orCreateRayTracingPipeline = m_activeGeneration->GetOrCreateRayTracing(initializer);
	return orCreateRayTracingPipeline;
}

void PipelineStateCache::ReloadShaders()
{
	PollRetiredGenerations();

	try
	{
		auto& dynamicRhi = m_deviceResources.GetDynamicRhi();
		auto replacement = std::make_unique<ShaderGeneration>(dynamicRhi, m_activeGeneration->GetNumber() + 1);
		replacement->CreatePipelinesOf(*m_activeGeneration);

		const RhiSubmissionState lastUse = m_deviceResources.CaptureLastSubmittedState();
		m_retiredGenerations.push_back({lastUse, std::exchange(m_activeGeneration, std::move(replacement))});
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::string("Shader runtime replacement validation failed; active generation remains unchanged. ") + error.what());
	}
}

void PipelineStateCache::PollRetiredGenerations() noexcept
{
	std::erase_if(
		m_retiredGenerations,
		[this](const RetiredGeneration& retired)
		{
			const bool bIsSubmissionStateComplete = m_deviceResources.IsSubmissionStateComplete(retired.LastUse);
			return bIsSubmissionStateComplete;
		});
}
