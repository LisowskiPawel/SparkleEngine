#include "../PCH.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "RenderPassRuntimeCache.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Pipeline/GraphicsPipelineMaterialization.h"
#include "Pipeline/PipelineMaterialization.h"
#include "RHI/Public/Bindings/RenderBindingLayout.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Shaders/ShaderParameterLayoutBuilder.h"

#include <algorithm>
#include <array>
#include <format>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace RenderPassRuntimeStorage
{
	struct ComputeRuntime final
	{
		PassParameterLayout ParameterLayout;
		std::unique_ptr<RenderBindingLayout> BindingLayout;
		std::unique_ptr<RenderPipeline> Pipeline;
	};

	struct RasterVariant final
	{
		GraphicsPipelineRequest Request;
		std::unique_ptr<RenderPipeline> Pipeline;
	};

	struct RasterRuntime final
	{
		PassParameterLayout ParameterLayout;
		std::array<ResolvedShader, 2> Shaders;
		std::unique_ptr<RenderBindingLayout> BindingLayout;
		std::vector<RasterVariant> Variants;

		const RenderPipeline& AddVariant(RenderHardwareInterface& hardware, const GraphicsPipelineRequest& request);
	};

	struct RayRuntime final
	{
		RayTracingPipelineComposition Definition;
		std::unique_ptr<RayTracingPipelineRuntime> Runtime;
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

		ResolvedShader Resolve(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& registration, const PassParameterLayout& layout) const;
		std::unique_ptr<ComputeRuntime> CreateCompute(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& registration) const;
		std::unique_ptr<RasterRuntime> CreateRaster(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel) const;
		const RayTracingPipelineRuntime& AddRayTracing(RenderHardwareInterface& hardware, const RayTracingPipelineComposition& composition);
	};

	const RenderPipeline& RasterRuntime::AddVariant(RenderHardwareInterface& hardware, const GraphicsPipelineRequest& request)
	{
		const auto& shader = Shaders.front();
		std::wstring debugName = Strings::ToWide(shader.Map->ResolveString(shader.Entry->ShaderName));
		debugName += L"_GraphicsVariant_";
		debugName += std::to_wstring(Variants.size());
		const auto desc = BuildGraphicsPipelineDesc(request, *BindingLayout, Shaders[0], Shaders[1], debugName.c_str());
		return *Variants.emplace_back(request, PipelineMaterialization::CreateGraphicsPipeline(hardware, desc)).Pipeline;
	}

	ResolvedShader ShaderGeneration::Resolve(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& registration, const PassParameterLayout& layout) const
	{
		const auto shader = ResolvedShader::Resolve(Map, Library, registration.TypeId, Target);
		PipelineMaterialization::ValidateResolvedShader(hardware, registration, shader, layout);
		return shader;
	}

	std::unique_ptr<ComputeRuntime> ShaderGeneration::CreateCompute(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& registration) const
	{
		auto runtime = std::make_unique<ComputeRuntime>();
		runtime->ParameterLayout = BuildShaderParameterLayout(registration);
		const auto shader = Resolve(hardware, registration, runtime->ParameterLayout);
		const std::wstring name = Strings::ToWide(registration.ShaderName);
		runtime->BindingLayout = PipelineMaterialization::CreateBindingLayout(hardware, runtime->ParameterLayout, std::span(&shader, 1), false, name.c_str());
		const ComputePipelineDesc desc{.BindingLayout = runtime->BindingLayout.get(), .ComputeShader = &shader, .DebugName = name.c_str()};
		runtime->Pipeline = PipelineMaterialization::CreateComputePipeline(hardware, desc);
		return runtime;
	}

	std::unique_ptr<RasterRuntime> ShaderGeneration::CreateRaster(RenderHardwareInterface& hardware, const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel) const
	{
		const ShaderRegistrationDesc* registrations[]{&vertex, &pixel};
		auto runtime = std::make_unique<RasterRuntime>();
		runtime->ParameterLayout = BuildShaderPipelineParameterLayout(registrations);
		runtime->Shaders = {Resolve(hardware, vertex, BuildShaderParameterLayout(vertex)), Resolve(hardware, pixel, BuildShaderParameterLayout(pixel))};
		const std::wstring name = Strings::ToWide(vertex.ShaderName);
		runtime->BindingLayout = PipelineMaterialization::CreateBindingLayout(hardware, runtime->ParameterLayout, runtime->Shaders, true, name.c_str());
		return runtime;
	}

	const RayTracingPipelineRuntime& ShaderGeneration::AddRayTracing(RenderHardwareInterface& hardware, const RayTracingPipelineComposition& composition)
	{
		auto runtime = RayTracingPipelineRuntime::Create(hardware, Map, Library, Target, Generation, composition);
		return *RayTracing.emplace_back(composition, std::move(runtime)).Runtime;
	}
}

static const ShaderRegistrationDesc& RequireRegistration(ShaderTypeId type)
{
	const auto* registration = GlobalShaderRegistry::FindById(type);
	if (!registration)
	{
		throw Diagnostics::Error("Active shader runtime has no replacement registration.");
	}
	return *registration;
}

RenderPassRuntimeCache::RenderPassRuntimeCache(RenderDeviceServices& deviceServices) :
    m_deviceServices(deviceServices),
    m_renderHardwareInterface(deviceServices.GetRenderHardwareInterface()),
    m_activeGeneration(OpenGeneration(1))
{
}

RenderPassRuntimeCache::~RenderPassRuntimeCache() noexcept = default;

std::uint64_t RenderPassRuntimeCache::GetShaderGeneration() const noexcept
{
	return m_activeGeneration != nullptr ? m_activeGeneration->Generation : 0;
}

std::uint64_t RenderPassRuntimeCache::GetShaderPublicationHash() const noexcept
{
	return m_activeGeneration != nullptr ? m_activeGeneration->Map.GetPublicationHash() : 0;
}

ComputePassPipelineRuntime RenderPassRuntimeCache::MaterializeComputeShaderRuntime(const ShaderRegistrationDesc& registration) const noexcept
{
	try
	{
		auto& generation = *m_activeGeneration;
		auto runtime = generation.Compute.find(registration.TypeId);
		if (runtime == generation.Compute.end())
		{
			runtime = generation.Compute.emplace(registration.TypeId, generation.CreateCompute(m_renderHardwareInterface, registration)).first;
		}
		return {*runtime->second->BindingLayout, *runtime->second->Pipeline};
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

RasterPassRuntime RenderPassRuntimeCache::MaterializeGraphicsShaderRuntime(
    const ShaderRegistrationDesc& vertex,
    const ShaderRegistrationDesc& pixel,
    const GraphicsPipelineRequest& request) const noexcept
{
	try
	{
		auto& generation = *m_activeGeneration;
		const auto shaders = std::pair{vertex.TypeId, pixel.TypeId};
		auto& raster = generation.Raster;
		auto entry = raster.find(shaders);
		if (entry == raster.end())
		{
			entry = raster.emplace(shaders, generation.CreateRaster(m_renderHardwareInterface, vertex, pixel)).first;
		}
		auto& runtime = *entry->second;
		const auto variant = std::ranges::find(runtime.Variants, request, &RenderPassRuntimeStorage::RasterVariant::Request);
		if (variant != runtime.Variants.end())
		{
			return {*runtime.BindingLayout, *variant->Pipeline};
		}
		return {*runtime.BindingLayout, runtime.AddVariant(m_renderHardwareInterface, request)};
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

const RayTracingPipelineRuntime& RenderPassRuntimeCache::MaterializeRayTracingRuntime(ShaderTypeId rayGeneration, const RayTracingPipelineComposition& composition) const noexcept
{
	if (composition.GetRayGeneration() != rayGeneration)
	{
		HandleRuntimeCreationFailure("Ray-tracing composition does not match the pass parameter shader.");
	}
	try
	{
		auto& generation = *m_activeGeneration;
		const auto entry = std::ranges::find(generation.RayTracing, composition, &RenderPassRuntimeStorage::RayRuntime::Definition);
		if (entry != generation.RayTracing.end())
		{
			return *entry->Runtime;
		}
		return generation.AddRayTracing(m_renderHardwareInterface, composition);
	}
	catch (const Diagnostics::Error& error)
	{
		HandleRuntimeCreationFailure(error.what());
	}
}

void RenderPassRuntimeCache::ReloadShaders()
{
	PollRetiredGenerations();
	if (m_activeGeneration == nullptr)
	{
		HandleRuntimeCreationFailure("Shader runtime generation has no active renderer owner.");
	}

	const std::uint64_t replacementGeneration = m_activeGeneration->Generation + 1;
	if (replacementGeneration == 0)
	{
		HandleRuntimeCreationFailure("Shader runtime generation identity exhausted.");
	}

	try
	{
		auto replacement = CreateReplacementGeneration(replacementGeneration);
		ActivateGeneration(std::move(replacement));
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::string("Shader runtime replacement validation failed; active generation remains unchanged. ") + error.what());
	}
}

std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> RenderPassRuntimeCache::CreateReplacementGeneration(std::uint64_t generation) const
{
	auto replacement = OpenGeneration(generation);
	for (const auto& [type, runtime] : m_activeGeneration->Compute)
	{
		replacement->Compute.emplace(type, replacement->CreateCompute(m_renderHardwareInterface, RequireRegistration(type)));
	}
	for (const auto& [types, runtime] : m_activeGeneration->Raster)
	{
		const auto& vertex = RequireRegistration(types.first);
		const auto& pixel = RequireRegistration(types.second);
		auto& restored = *replacement->Raster.emplace(types, replacement->CreateRaster(m_renderHardwareInterface, vertex, pixel)).first->second;
		for (const auto& variant : runtime->Variants)
		{
			restored.AddVariant(m_renderHardwareInterface, variant.Request);
		}
	}
	for (const auto& entry : m_activeGeneration->RayTracing)
	{
		replacement->AddRayTracing(m_renderHardwareInterface, entry.Definition);
	}
	return replacement;
}

void RenderPassRuntimeCache::ActivateGeneration(std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> replacement)
{
	auto& retired = m_retiredGenerations.emplace_back();
	retired.LastUse = m_deviceServices.CaptureLastSubmittedState();
	retired.Runtime = std::move(m_activeGeneration);
	m_activeGeneration = std::move(replacement);
}

std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> RenderPassRuntimeCache::OpenGeneration(std::uint64_t generation) const
{
	const Files::FileSetReadScope publication(Filesystem::GetCookedShaderRootPath());
	auto result = std::make_unique<RenderPassRuntimeStorage::ShaderGeneration>();
	result->Generation = generation;
	result->Target = GetRuntimeShaderTarget(m_renderHardwareInterface.GetCapabilities().RuntimeShaderBinaryFormat);
	result->Library = CookedShaderLibrary::Open(Filesystem::GetCookedShaderLibraryPath());
	result->Map = GlobalShaderMap::Open(Filesystem::GetGlobalShaderMapPath(), result->Library);
	ValidateGenerationContracts(*result);
	return result;
}

void RenderPassRuntimeCache::ValidateGenerationContracts(const RenderPassRuntimeStorage::ShaderGeneration& generation)
{
	std::unordered_set<ShaderTypeId> registeredShaderTypes;
	for (const ShaderRegistrationDesc& registration : GlobalShaderRegistry::GetRegistrations())
	{
		if (registration.TypeId == 0 || !registeredShaderTypes.insert(registration.TypeId).second)
		{
			throw Diagnostics::Error("Renderer shader registration catalog contains an invalid or duplicate shader type.");
		}

		const GlobalShaderMapEntry* const entry = generation.Map.Find(registration.TypeId, generation.Target);
		if (entry == nullptr)
		{
			throw Diagnostics::Error(std::format("Shader '{}' is missing from the active-target global shader map.", registration.ShaderName));
		}

		const PassParameterLayout parameterLayout = BuildShaderParameterLayout(registration);
		const std::uint64_t expectedParameterSignature = BuildShaderParameterSignature(parameterLayout);
		const bool bShaderNameMatches = generation.Map.ResolveString(entry->ShaderName) == registration.ShaderName;
		const bool bEntryPointMatches = bShaderNameMatches && generation.Map.ResolveString(entry->EntryPoint) == registration.EntryPoint;
		const bool bShaderMetadataMatchesStage = bEntryPointMatches && entry->Stage == registration.Stage;
		const bool bShaderMetadataMatches = bShaderMetadataMatchesStage && (entry->Features == registration.Features);

		const bool bRayContractMatchesRayTracing = bShaderMetadataMatches && entry->RayPayloadSizeInBytes == registration.RayTracing.PayloadSizeInBytes;
		const bool bAttributeSizeMatches = bRayContractMatchesRayTracing && (entry->RayAttributeSizeInBytes == registration.RayTracing.AttributeSizeInBytes);
		const bool bRayTracingContractMatches = bAttributeSizeMatches && (entry->MinimumRayRecursionDepth == registration.RayTracing.MinimumRecursionDepth);

		const bool bLocalRecordMatchesRayTracing = bRayTracingContractMatches && entry->LocalRecordSizeInBytes == registration.RayTracing.LocalRecordSizeInBytes;
		const bool bLocalRecordMatches = bLocalRecordMatchesRayTracing && (entry->LocalRecordSignature == registration.RayTracing.LocalRecordSignature);

		const bool bParameterSignatureMatches = bLocalRecordMatches && entry->ParameterSignature == expectedParameterSignature;

		if (!bParameterSignatureMatches)
		{
			const std::string message = std::format(
			    "Shader '{}' map entry does not match its registered contract (parameter signature map={:016X}, runtime={:016X}).",
			    registration.ShaderName,
			    entry->ParameterSignature,
			    expectedParameterSignature);

			throw Diagnostics::Error(message);
		}
	}
}

void RenderPassRuntimeCache::PollRetiredGenerations() noexcept
{
	m_retiredGenerations.erase(
	    std::remove_if(
	        m_retiredGenerations.begin(),
	        m_retiredGenerations.end(),
	        [this](const RetiredShaderRuntimeGeneration& generation) noexcept { return m_deviceServices.IsSubmissionStateComplete(generation.LastUse); }),
	    m_retiredGenerations.end());
}

[[noreturn]] void RenderPassRuntimeCache::HandleRuntimeCreationFailure(std::string_view errorMessage) const
{
	SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogRenderer, "Renderer");
	Diagnostics::Fatal(LogRenderer, __FILE__, __LINE__, errorMessage);
}
