// Finds the cooked code and reflection of a shader type for the active target.

#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Shaders/ShaderMapRanges.h"

#include <algorithm>
#include <utility>

using ShaderMapRanges::ContainsString;

const GlobalShaderMapEntry* GlobalShaderMap::Find(ShaderTypeId shaderType, ShaderTarget target) const noexcept
{
	const auto found = std::lower_bound(
		m_entries.begin(),
		m_entries.end(),
		std::pair{shaderType, target},
		[](const GlobalShaderMapEntry& entry, const std::pair<ShaderTypeId, ShaderTarget>& key)
		{
			const bool bMatches = std::pair{entry.ShaderType, entry.Target} < key;
			return bMatches;
		});

	const bool bFoundType = found != m_entries.end() && found->ShaderType == shaderType;
	const auto globalShaderMapEntry = bFoundType && found->Target == target ? &*found : nullptr;
	return globalShaderMapEntry;
}

std::string_view GlobalShaderMap::ResolveString(ShaderMapStringRef ref) const noexcept
{
	const bool bContainsString = ContainsString(m_stringTable, ref);
	if (!bContainsString)
	{
		return {};
	}

	std::string_view string = {reinterpret_cast<const char*>(m_stringTable.data() + ref.OffsetInBytes), ref.SizeInBytes};
	return string;
}

std::span<const CookedShaderResourceBindingRecord> GlobalShaderMap::GetResourceBindings(const GlobalShaderMapEntry& entry) const noexcept
{
	const auto& reflection = m_reflectionRecords[entry.ReflectionRecordIndex];
	auto resourceBindings = std::span(m_resourceBindings).subspan(reflection.ResourceBindingOffset, reflection.ResourceBindingCount);
	return resourceBindings;
}
