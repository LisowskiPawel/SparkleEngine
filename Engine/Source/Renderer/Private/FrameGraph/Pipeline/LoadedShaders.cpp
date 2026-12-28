// One load of the cooked shaders, checked against the shaders this build registers and against what the device can run.

#include "FrameGraph/Pipeline/LoadedShaders.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"

#include <format>

struct ShaderCapabilityRequirement final
{
	ShaderFeatureFlags Feature;
	bool bSupported;
	const char* Name;
};

LoadedShaders::LoadedShaders(const RhiCapabilities& capabilities) :
	m_capabilities(capabilities),
	m_target(GetRuntimeShaderTarget(capabilities.RuntimeShaderBinaryFormat))
{
	const std::filesystem::path shaderRoot = Filesystem::GetCookedShaderRootPath();
	const Files::DirectoryReadLock shaderFiles(shaderRoot);
	m_library = CookedShaderLibrary::Open(shaderRoot / kCookedShaderLibraryFileName);
	m_map = GlobalShaderMap::Open(shaderRoot / kGlobalShaderMapFileName, m_library);

	ShaderTypeId previousType = 0;
	for (const ShaderRegistrationDesc& registration : GlobalShaderRegistry::GetRegistrations())
	{
		if (registration.TypeId <= previousType)
		{
			throw Diagnostics::Error("Renderer shader registration catalog contains an invalid or duplicate shader type.");
		}
		previousType = registration.TypeId;
		ValidateEntry(registration);
	}
}

void LoadedShaders::ValidateEntry(const ShaderRegistrationDesc& registration) const
{
	const GlobalShaderMapEntry* const entry = m_map.Find(registration.TypeId, m_target);
	if (entry == nullptr)
	{
		throw Diagnostics::Error(std::format("Shader '{}' is missing from the active-target global shader map.", registration.ShaderName));
	}

	const std::vector<ShaderParameterDesc> parameters = BuildShaderParameterLayout(registration);
	const ShaderParameterSignature expectedSignature = BuildShaderParameterSignature(parameters);
	const bool bIdentityMatches = m_map.ResolveString(entry->ShaderName) == registration.ShaderName && m_map.ResolveString(entry->EntryPoint) == registration.EntryPoint;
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

ResolvedShader LoadedShaders::Resolve(const ShaderRegistrationDesc& registration) const
{
	const ResolvedShader shader = ResolvedShader::Resolve(m_map, m_library, registration.TypeId, m_target);
	if (!shader.IsValid())
	{
		throw Diagnostics::Error(std::format("Shader '{}' did not resolve through the active global shader map.", registration.ShaderName));
	}

	const bool bDescriptorIndexing = m_capabilities.DescriptorIndexing.bNonUniformSampledImages && m_capabilities.DescriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const ShaderCapabilityRequirement requirements[]{
		{ShaderFeatureFlags::UsesAccelerationStructure, m_capabilities.RayTracing.bSupportsAccelerationStructure, "ray tracing"},
		{ShaderFeatureFlags::UsesInlineRayQuery, m_capabilities.RayTracing.bSupportsInlineRayQuery, "inline ray query"},
		{ShaderFeatureFlags::UsesDescriptorIndexing, bDescriptorIndexing, "descriptor indexing"},
		{ShaderFeatureFlags::UsesFloat64, m_capabilities.bSupportsShaderFloat64, "float64 arithmetic"}};
	for (const ShaderCapabilityRequirement& requirement : requirements)
	{
		if (HasShaderFeature(shader.Entry->Features, requirement.Feature) && !requirement.bSupported)
		{
			const char* backend = RhiBackendApiToString(m_capabilities.BackendApi);
			throw Diagnostics::Error(std::format("Shader '{}' requires {}, but backend '{}' does not support it.", registration.ShaderName, requirement.Name, backend));
		}
	}
	return shader;
}
