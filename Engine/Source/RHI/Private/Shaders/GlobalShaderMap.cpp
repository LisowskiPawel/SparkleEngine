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
		{ return entry.ShaderType < key.first || (entry.ShaderType == key.first && entry.Target < key.second); });

	return found != m_entries.end() && found->ShaderType == shaderType && found->Target == target ? &*found : nullptr;
}

std::string_view GlobalShaderMap::ResolveString(ShaderMapStringRef ref) const noexcept
{
	if (!ContainsString(m_stringTable, ref))
	{
		return {};
	}
	return {reinterpret_cast<const char*>(m_stringTable.data() + ref.OffsetInBytes), ref.SizeInBytes};
}

std::span<const CookedShaderResourceBindingRecord> GlobalShaderMap::GetResourceBindings(const GlobalShaderMapEntry& entry) const noexcept
{
	const auto& reflection = m_reflectionRecords[entry.ReflectionRecordIndex];
	return std::span(m_resourceBindings).subspan(reflection.ResourceBindingOffset, reflection.ResourceBindingCount);
}
