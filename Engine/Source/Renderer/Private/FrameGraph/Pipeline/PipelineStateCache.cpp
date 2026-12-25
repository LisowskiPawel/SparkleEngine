#include "PCH.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "FrameGraph/Pipeline/PipelineStateCache.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Strings/StringUtils.h"
#include "FrameGraph/Pipeline/PipelineMaterialization.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"

#include <algorithm>
#include <array>
#include <format>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>

namespace RenderPassRuntimeStorage
{
	struct ComputeRuntime final
	{
		ShaderParameterLayout ParameterLayout;
		std::unique_ptr<RhiBindingLayout> BindingLayout;
		std::unique_ptr<RhiPipeline> Pipeline;
	};

	struct RasterVariant final
	{
		// Fixed-function state and attachment formats; shaders and layout belong to the runtime.
		RhiGraphicsPipelineDesc State;
		std::unique_ptr<RhiPipeline> Pipeline;
	};

	struct RasterRuntime final
	{
		ShaderParameterLayout ParameterLayout;
		std::array<ResolvedShader, 2> Shaders;
		std::unique_ptr<RhiBindingLayout> BindingLayout;
		std::vector<RasterVariant> Variants;

		const RhiPipeline& AddVariant(DynamicRhi& hardware, const RhiGraphicsPipelineDesc& state);
	};

	struct RayRuntime final
	{
		RayTracingPipelineInitializer Definition;
		std::unique_ptr<RayTracingPipelineState> Runtime;
	};

	struct ShaderGeneration final
	{
		std::uint64_t Generation = 1;
		ShaderTarget Target = kDefaultShaderTarget;
		CookedShaderLibrary Library;
		GlobalShaderMap Map;
		// Native binding layouts borrow parameter layouts through command recording.
		std::unordered_map<ShaderTypeId, std::unique_ptr<ComputeRuntime>> Compute;
		std::map<std::pair<ShaderTypeId, ShaderTypeId>, std::unique_ptr<RasterRuntime>> Raster;
		std::vector<RayRuntime> RayTracing;

		ResolvedShader Resolve(DynamicRhi& hardware, const ShaderRegistrationDesc& registration) const;
		std::unique_ptr<ComputeRuntime> CreateCompute(DynamicRhi& hardware, const ShaderRegistrationDesc& registration) const;
		std::unique_ptr<RasterRuntime> CreateRaster(DynamicRhi& hardware, const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel) const;
		const RayTracingPipelineState& AddRayTracing(DynamicRhi& hardware, const RayTracingPipelineInitializer& composition);
	};

	const RhiPipeline& RasterRuntime::AddVariant(DynamicRhi& hardware, const RhiGraphicsPipelineDesc& state)
	{
		const auto& shader = Shaders.front();
		std::wstring debugName = Strings::ToWide(shader.Map->ResolveString(shader.Entry->ShaderName));
		debugName += L"_GraphicsVariant_";
		debugName += std::to_wstring(Variants.size());
		RhiGraphicsPipelineDesc desc = state;
		desc.BindingLayout = BindingLayout.get();
		desc.VertexShader = &Shaders[0];
		desc.PixelShader = &Shaders[1];
		desc.DebugName = debugName.c_str();
		return *Variants.emplace_back(state, hardware.CreateGraphicsPipeline(desc)).Pipeline;
	}

	ResolvedShader ShaderGeneration::Resolve(DynamicRhi& hardware, const ShaderRegistrationDesc& registration) const
	{
		return PipelineMaterialization::ResolveShader(hardware, Map, Library, registration, Target);
	}

	std::unique_ptr<ComputeRuntime> ShaderGeneration::CreateCompute(DynamicRhi& hardware, const ShaderRegistrationDesc& registration) const
	{
		auto runtime = std::make_unique<ComputeRuntime>();
		runtime->ParameterLayout = BuildShaderParameterLayout(registration);
		const auto shader = Resolve(hardware, registration);
		const std::wstring name = Strings::ToWide(registration.ShaderName);
		runtime->BindingLayout = PipelineMaterialization::CreateBindingLayout(hardware, runtime->ParameterLayout, std::span(&shader, 1), false, name.c_str());
		const RhiComputePipelineDesc desc{.BindingLayout = runtime->BindingLayout.get(), .ComputeShader = &shader, .DebugName = name.c_str()};
		runtime->Pipeline = hardware.CreateComputePipeline(desc);
		return runtime;
	}

	std::unique_ptr<RasterRuntime> ShaderGeneration::CreateRaster(DynamicRhi& hardware, const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel) const
	{
		const ShaderRegistrationDesc* registrations[]{&vertex, &pixel};
		auto runtime = std::make_unique<RasterRuntime>();
		runtime->ParameterLayout = BuildShaderPipelineParameterLayout(registrations);
		runtime->Shaders = {Resolve(hardware, vertex), Resolve(hardware, pixel)};
		const std::wstring name = Strings::ToWide(vertex.ShaderName);
		runtime->BindingLayout = PipelineMaterialization::CreateBindingLayout(hardware, runtime->ParameterLayout, runtime->Shaders, true, name.c_str());
		return runtime;
	}

	const RayTracingPipelineState& ShaderGeneration::AddRayTracing(DynamicRhi& hardware, const RayTracingPipelineInitializer& composition)
	{
		auto runtime = std::make_unique<RayTracingPipelineState>(hardware, Map, Library, Target, Generation, composition);
		return *RayTracing.emplace_back(composition, std::move(runtime)).Runtime;
	}
}

PipelineStateCache::PipelineStateCache(RhiDeviceResources& deviceResources) :
	m_deviceResources(deviceResources),
	m_rhi(deviceResources.GetDynamicRhi()),
	m_activeGeneration(OpenGeneration(1))
{
}

PipelineStateCache::~PipelineStateCache() noexcept = default;

std::uint64_t PipelineStateCache::GetShaderGeneration() const noexcept
{
	return m_activeGeneration->Generation;
}

PipelineState PipelineStateCache::GetOrCreateComputePipeline(const ShaderRegistrationDesc& registration) const noexcept
{
	try
	{
		auto& generation = *m_activeGeneration;
		auto runtime = generation.Compute.find(registration.TypeId);
		if (runtime == generation.Compute.end())
		{
			runtime = generation.Compute.emplace(registration.TypeId, generation.CreateCompute(m_rhi, registration)).first;
		}
		return {*runtime->second->BindingLayout, *runtime->second->Pipeline};
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

PipelineState PipelineStateCache::GetOrCreateGraphicsPipeline(
	const ShaderRegistrationDesc& vertex,
	const ShaderRegistrationDesc& pixel,
	const RhiGraphicsPipelineDesc& state) const noexcept
{
	try
	{
		auto& generation = *m_activeGeneration;
		const auto shaders = std::pair{vertex.TypeId, pixel.TypeId};
		auto& raster = generation.Raster;
		auto entry = raster.find(shaders);
		if (entry == raster.end())
		{
			entry = raster.emplace(shaders, generation.CreateRaster(m_rhi, vertex, pixel)).first;
		}
		auto& runtime = *entry->second;
		const auto variant = std::ranges::find(runtime.Variants, state, &RenderPassRuntimeStorage::RasterVariant::State);
		if (variant != runtime.Variants.end())
		{
			return {*runtime.BindingLayout, *variant->Pipeline};
		}
		return {*runtime.BindingLayout, runtime.AddVariant(m_rhi, state)};
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

const RayTracingPipelineState& PipelineStateCache::GetOrCreateRayTracingPipeline(const RayTracingPipelineInitializer& composition) const noexcept
{
	try
	{
		auto& generation = *m_activeGeneration;
		const auto entry = std::ranges::find(generation.RayTracing, composition, &RenderPassRuntimeStorage::RayRuntime::Definition);
		if (entry != generation.RayTracing.end())
		{
			return *entry->Runtime;
		}
		return generation.AddRayTracing(m_rhi, composition);
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

void PipelineStateCache::ReloadShaders()
{
	PollRetiredGenerations();
	try
	{
		auto replacement = CreateReplacementGeneration(m_activeGeneration->Generation + 1);
		ActivateGeneration(std::move(replacement));
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::string("Shader runtime replacement validation failed; active generation remains unchanged. ") + error.what());
	}
}

std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> PipelineStateCache::CreateReplacementGeneration(std::uint64_t generation) const
{
	auto replacement = OpenGeneration(generation);
	for (const auto& [type, runtime] : m_activeGeneration->Compute)
	{
		const ShaderRegistrationDesc& registration = GlobalShaderRegistry::RequireById(type);
		replacement->Compute.emplace(type, replacement->CreateCompute(m_rhi, registration));
	}
	for (const auto& [types, runtime] : m_activeGeneration->Raster)
	{
		const auto& vertex = GlobalShaderRegistry::RequireById(types.first);
		const auto& pixel = GlobalShaderRegistry::RequireById(types.second);
		auto& restored = *replacement->Raster.emplace(types, replacement->CreateRaster(m_rhi, vertex, pixel)).first->second;
		for (const auto& variant : runtime->Variants)
		{
			restored.AddVariant(m_rhi, variant.State);
		}
	}
	for (const auto& entry : m_activeGeneration->RayTracing)
	{
		replacement->AddRayTracing(m_rhi, entry.Definition);
	}
	return replacement;
}

void PipelineStateCache::ActivateGeneration(std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> replacement)
{
	auto& retired = m_retiredGenerations.emplace_back();
	retired.LastUse = m_deviceResources.CaptureLastSubmittedState();
	retired.Runtime = std::move(m_activeGeneration);
	m_activeGeneration = std::move(replacement);
}

std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> PipelineStateCache::OpenGeneration(std::uint64_t generation) const
{
	const Files::DirectoryReadLock publication(Filesystem::GetCookedShaderRootPath());
	auto result = std::make_unique<RenderPassRuntimeStorage::ShaderGeneration>();
	result->Generation = generation;
	result->Target = GetRuntimeShaderTarget(m_rhi.GetCapabilities().RuntimeShaderBinaryFormat);
	result->Library = CookedShaderLibrary::Open(Filesystem::GetCookedShaderLibraryPath());
	result->Map = GlobalShaderMap::Open(Filesystem::GetGlobalShaderMapPath(), result->Library);
	ValidateGenerationContracts(*result);
	return result;
}

void PipelineStateCache::ValidateGenerationContracts(const RenderPassRuntimeStorage::ShaderGeneration& generation)
{
	ShaderTypeId previousType = 0;
	for (const ShaderRegistrationDesc& registration : GlobalShaderRegistry::GetRegistrations())
	{
		if (registration.TypeId <= previousType)
		{
			throw Diagnostics::Error("Renderer shader registration catalog contains an invalid or duplicate shader type.");
		}
		previousType = registration.TypeId;

		const GlobalShaderMapEntry* const entry = generation.Map.Find(registration.TypeId, generation.Target);
		if (entry == nullptr)
		{
			throw Diagnostics::Error(std::format("Shader '{}' is missing from the active-target global shader map.", registration.ShaderName));
		}

		const auto expectedLayout = BuildShaderParameterLayout(registration);
		const auto expectedSignature = BuildShaderParameterSignature(expectedLayout);
		const bool bIdentityMatches = generation.Map.ResolveString(entry->ShaderName) == registration.ShaderName && generation.Map.ResolveString(entry->EntryPoint) == registration.EntryPoint;
		const bool bMetadataMatches = entry->Stage == registration.Stage && entry->Features == registration.Features && entry->GetRayTracingMetadata() == registration.RayTracing;
		if (!bIdentityMatches || !bMetadataMatches || entry->ParameterSignature != expectedSignature)
		{
			throw Diagnostics::Error(
				std::format(
					"Shader '{}' map entry does not match its registered contract (parameter signature map={:016X}, runtime={:016X}).",
					registration.ShaderName,
					entry->ParameterSignature,
					expectedSignature));
		}
	}
}

void PipelineStateCache::PollRetiredGenerations() noexcept
{
	std::erase_if(m_retiredGenerations, [this](const RetiredShaderRuntimeGeneration& generation) { return m_deviceResources.IsSubmissionStateComplete(generation.LastUse); });
}

[[noreturn]] void PipelineStateCache::HandleRuntimeCreationFailure(std::string_view errorMessage) const
{
	SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogRenderer, "Renderer");
	Diagnostics::Fatal(LogRenderer, __FILE__, __LINE__, errorMessage);
}
