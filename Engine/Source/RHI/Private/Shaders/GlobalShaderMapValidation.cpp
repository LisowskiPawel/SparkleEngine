// Rejects a cooked shader map with malformed or inconsistent entries before anything reads them.

#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Shaders/ShaderMapRanges.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <string_view>
#include <utility>

using ShaderMapRanges::ContainsRange;
using ShaderMapRanges::ContainsString;

static void ValidateEntryKey(const GlobalShaderMapEntry& entry, const GlobalShaderMapEntry* previous)
{
	const bool bOrdered = previous == nullptr || std::pair{previous->ShaderType, previous->Target} < std::pair{entry.ShaderType, entry.Target};
	constexpr auto knownFeatures = static_cast<std::uint32_t>(ShaderFeatureFlags::UsesInlineRayQuery) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesAccelerationStructure)
		| static_cast<std::uint32_t>(ShaderFeatureFlags::UsesDescriptorIndexing) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesFloat64);

	const bool bHasCode = entry.ShaderType != 0 && entry.CodeHash != 0;
	const bool bHasShaderKey = bHasCode && entry.ParameterSignature != 0;
	const bool bHasCompiler = entry.CompileInputHash != 0 && entry.BackendVersion != 0;
	const bool bHasIdentity = bHasShaderKey && bHasCompiler;
	const bool bKnownTarget = entry.Stage < ShaderStage::Count && IsShaderTarget(entry.Target);
	const bool bKnownFeatures = (static_cast<std::uint32_t>(entry.Features) & ~knownFeatures) == 0;
	const bool bInvalidIdentity = !bOrdered || !bHasIdentity;
	const bool bUnsupportedShader = !bKnownTarget || !bKnownFeatures;
	const bool bInvalidShader = bInvalidIdentity || bUnsupportedShader;
	if (bInvalidShader)
	{
		throw Diagnostics::Error("Global shader map contains an invalid or duplicate logical key.");
	}
}

void GlobalShaderMap::ValidateEntryMetadata(const GlobalShaderMapEntry& entry) const
{
	const ShaderMapStringRef names[] = {entry.ShaderName, entry.EntryPoint, entry.BackendName, entry.CodegenTarget};
	const bool bNamesInRange = std::ranges::all_of(
		names,
		[this](ShaderMapStringRef name)
		{
			const bool bMatches = name.IsValid() && ContainsString(m_stringTable, name);
			return bMatches;
		});
	const bool bBindingsReserved = entry.ReservedBindings[0] == 0 && entry.ReservedBindings[1] == 0;
	const bool bInvalidBindings = !bNamesInRange || !bBindingsReserved;
	const bool bInvalidReflection = bInvalidBindings || entry.ReflectionRecordIndex >= m_reflectionRecords.size();
	if (bInvalidReflection)
	{
		throw Diagnostics::Error("Global shader map entry contains an out-of-range metadata reference.");
	}

	const auto shaderName = ResolveString(entry.ShaderName);
	const ShaderTypeId shaderType = BuildShaderTypeId(shaderName);
	const bool bShaderMismatch = shaderType != entry.ShaderType || ResolveString(entry.CodegenTarget) != GetShaderTargetName(entry.Target);
	if (bShaderMismatch)
	{
		throw Diagnostics::Error("Global shader map entry contains inconsistent identity or target provenance.");
	}

	const auto& reflection = m_reflectionRecords[entry.ReflectionRecordIndex];
	const auto resourceBindingCount = m_resourceBindings.size();
	const bool bResourcesInRange = ContainsRange(resourceBindingCount, reflection.ResourceBindingOffset, reflection.ResourceBindingCount);
	const bool bInvalidResources = !bResourcesInRange
		|| std::ranges::any_of(
			reflection.Reserved,
			[](std::uint32_t value)
			{
				const bool bMatches = value != 0;
				return bMatches;
			});
	if (bInvalidResources)
	{
		throw Diagnostics::Error("Global shader map contains an out-of-range reflection record.");
	}

	for (const CookedShaderResourceBindingRecord& resource : GetResourceBindings(entry))
	{
		const ShaderMapStringRef name{resource.NameOffsetInBytes, resource.NameSizeInBytes};
		const bool bValidName = name.IsValid() && ContainsString(m_stringTable, name);
		const bool bResourceInRange = bValidName && resource.ArrayCount != 0;
		const bool bReservedWordsClear = resource.Reserved0 == 0 && resource.Reserved1 == 0;
		const bool bReservedFieldsValid = bReservedWordsClear && resource.ReservedBufferIndex == kReservedReflectionBufferIndex;
		const bool bInvalidResource = !bResourceInRange || !bReservedFieldsValid;
		if (bInvalidResource)
		{
			throw Diagnostics::Error("Global shader map contains an invalid reflected resource binding.");
		}
	}
}

void GlobalShaderMap::ValidateEntries(const CookedShaderLibrary& library) const
{
	const GlobalShaderMapEntry* previous = nullptr;
	for (const GlobalShaderMapEntry& entry : m_entries)
	{
		ValidateEntryKey(entry, previous);
		const bool bInvalidBinary = entry.BinaryFormat != GetShaderBinaryFormat(entry.Target) || library.Find(entry.CodeHash) == nullptr;
		if (bInvalidBinary)
		{
			throw Diagnostics::Error("Global shader map entry references missing or incompatible shader code.");
		}

		const bool bRayTracingFieldsReserved = entry.ReservedRayTracingFields[0] == 0 && entry.ReservedRayTracingFields[1] == 0;
		const bool bInvalidReservedFields = !bRayTracingFieldsReserved || entry.ReservedRayTracingSignature != 0;
		const bool bInvalidMetadata = bInvalidReservedFields || entry.GetRayTracingMetadata().FindContractError(entry.Stage);
		if (bInvalidMetadata)
		{
			throw Diagnostics::Error("Global shader map entry contains an invalid ray-tracing contract.");
		}

		ValidateEntryMetadata(entry);
		previous = &entry;
	}
}
