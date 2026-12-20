#include "Shaders/GlobalShaderMap.h"
#include "Shaders/ShaderMapRanges.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <string_view>

using ShaderMapRanges::ContainsRange;
using ShaderMapRanges::ContainsString;

static void ValidateEntryKey(const GlobalShaderMapEntry& entry, const GlobalShaderMapEntry* previous)
{
	const bool bOrdered = previous == nullptr || previous->ShaderType < entry.ShaderType
		|| (previous->ShaderType == entry.ShaderType && previous->Target < entry.Target);
	constexpr auto knownFeatures = static_cast<std::uint32_t>(ShaderFeatureFlags::UsesInlineRayQuery) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesAccelerationStructure)
		| static_cast<std::uint32_t>(ShaderFeatureFlags::UsesDescriptorIndexing) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesFloat64);

	const bool bHasIdentity = entry.ShaderType != 0 && entry.CodeHash != 0 && entry.ParameterSignature != 0 && entry.CompileInputHash != 0 && entry.BackendVersion != 0;
	const bool bKnownTarget = entry.Stage < ShaderStage::Count && IsShaderTarget(entry.Target);
	const bool bKnownFeatures = (static_cast<std::uint32_t>(entry.Features) & ~knownFeatures) == 0;
	if (!bOrdered || !bHasIdentity || !bKnownTarget || !bKnownFeatures)
	{
		throw Diagnostics::Error("Global shader map contains an invalid or duplicate logical key.");
	}
}

static void ValidateRayTracingContract(const GlobalShaderMapEntry& entry)
{
	const bool bHasLocalRecord = entry.LocalRecordSizeInBytes != 0;
	const bool bLocalRecordMismatch = bHasLocalRecord != (entry.LocalRecordSignature != 0);
	const bool bHasSharedContract = entry.RayPayloadSizeInBytes != 0 || entry.RayAttributeSizeInBytes != 0 || entry.MinimumRayRecursionDepth != 0;
	const bool bHasCompleteSharedContract = entry.RayPayloadSizeInBytes != 0 && entry.RayAttributeSizeInBytes != 0 && entry.MinimumRayRecursionDepth != 0;
	const bool bRayGeneration = entry.Stage == ShaderStage::RayGeneration;
	const bool bInvalidSharedContract = bRayGeneration ? !bHasCompleteSharedContract : bHasSharedContract;
	const bool bMisplacedLocalRecord = bHasLocalRecord && !IsRayTracingShaderStage(entry.Stage);
	if (bLocalRecordMismatch || bInvalidSharedContract || bMisplacedLocalRecord)
	{
		throw Diagnostics::Error("Global shader map entry contains an invalid ray-tracing contract.");
	}
}

void GlobalShaderMap::ValidateEntryMetadata(const GlobalShaderMapEntry& entry) const
{
	const ShaderMapStringRef names[] = {entry.ShaderName, entry.EntryPoint, entry.BackendName, entry.CodegenTarget};
	const bool bNamesInRange = std::ranges::all_of(names, [this](ShaderMapStringRef name) { return name.IsValid() && ContainsString(m_stringTable, name); });
	const bool bBindingsReserved = entry.ReservedBindings[0] == 0 && entry.ReservedBindings[1] == 0;
	if (!bNamesInRange || !bBindingsReserved || entry.ReflectionRecordIndex >= m_reflectionRecords.size())
	{
		throw Diagnostics::Error("Global shader map entry contains an out-of-range metadata reference.");
	}

	const ShaderTypeId shaderType = BuildShaderTypeId(ResolveString(entry.ShaderName));
	if (shaderType != entry.ShaderType || ResolveString(entry.CodegenTarget) != GetShaderTargetName(entry.Target))
	{
		throw Diagnostics::Error("Global shader map entry contains inconsistent identity or target provenance.");
	}

	const auto& reflection = m_reflectionRecords[entry.ReflectionRecordIndex];
	const bool bResourcesInRange = ContainsRange(m_resourceBindings.size(), reflection.ResourceBindingOffset, reflection.ResourceBindingCount);
	if (!bResourcesInRange || std::ranges::any_of(reflection.Reserved, [](std::uint32_t value) { return value != 0; }))
	{
		throw Diagnostics::Error("Global shader map contains an out-of-range reflection record.");
	}

	for (const CookedShaderResourceBindingRecord& resource : GetResourceBindings(entry))
	{
		const ShaderMapStringRef name{resource.NameOffsetInBytes, resource.NameSizeInBytes};
		const bool bResourceInRange = name.IsValid() && ContainsString(m_stringTable, name) && resource.ArrayCount != 0;
		const bool bReservedFieldsValid = resource.Reserved0 == 0 && resource.Reserved1 == 0 && resource.ReservedBufferIndex == kReservedReflectionBufferIndex;
		if (!bResourceInRange || !bReservedFieldsValid)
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
		if (entry.BinaryFormat != GetShaderBinaryFormat(entry.Target) || library.Find(entry.CodeHash) == nullptr)
		{
			throw Diagnostics::Error("Global shader map entry references missing or incompatible shader code.");
		}
		ValidateRayTracingContract(entry);
		ValidateEntryMetadata(entry);
		previous = &entry;
	}
}
