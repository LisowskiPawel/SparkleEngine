#include "Cooking/Publication/ReflectionSerializer.h"

#include "RHI/Public/Shaders/GlobalShaderMap.h"

void AppendShaderReflection(const ShaderReflection& reflection, Strings::StringTableBuilder& strings, ShaderReflectionTables& tables)
{
	tables.reflectionRecords.push_back(
	    {.ResourceBindingOffset = static_cast<std::uint32_t>(tables.resourceBindings.size()), .ResourceBindingCount = static_cast<std::uint32_t>(reflection.Bindings.size())});
	for (const auto& binding : reflection.Bindings)
	{
		const auto name = strings.Add(binding.Name);
		tables.resourceBindings.push_back(
		    {.NameOffsetInBytes = name.OffsetInBytes,
		        .NameSizeInBytes = name.SizeInBytes,
		        .Kind = binding.Kind,
		        .Dimension = binding.Dimension,
		        .Set = binding.Set,
		        .Slot = binding.Slot,
		        .ArrayCount = binding.ArrayCount});
	}
}

void AppendShaderReflection(const GlobalShaderMap& map, const GlobalShaderMapEntry& entry, Strings::StringTableBuilder& strings, ShaderReflectionTables& tables)
{
	const auto& reflection = map.GetReflection(entry);
	const auto source = map.GetResourceBindings().subspan(reflection.ResourceBindingOffset, reflection.ResourceBindingCount);
	tables.reflectionRecords.push_back({.ResourceBindingOffset = static_cast<std::uint32_t>(tables.resourceBindings.size()), .ResourceBindingCount = reflection.ResourceBindingCount});
	for (const auto& binding : source)
	{
		const auto name = strings.Add(map.ResolveString({binding.NameOffsetInBytes, binding.NameSizeInBytes}));
		tables.resourceBindings.push_back(
		    {.NameOffsetInBytes = name.OffsetInBytes,
		        .NameSizeInBytes = name.SizeInBytes,
		        .Kind = binding.Kind,
		        .Dimension = binding.Dimension,
		        .Set = binding.Set,
		        .Slot = binding.Slot,
		        .ArrayCount = binding.ArrayCount});
	}
}
