#include "PCH.h"

#include "Cooking/Publication/ReflectionSerializer.h"

#include "RHI/Public/Shaders/GlobalShaderMap.h"

void AppendShaderReflection(const ShaderReflection& reflection, Strings::StringTableBuilder& stringTable, ShaderReflectionTables& tables)
{
	const CookedShaderReflectionRecord record{
	    .ResourceBindingOffset = static_cast<std::uint32_t>(tables.resourceBindings.size()),
	    .ResourceBindingCount = static_cast<std::uint32_t>(reflection.Bindings.size()),
	    .ConstantBufferOffset = static_cast<std::uint32_t>(tables.constantBuffers.size()),
	    .ConstantBufferCount = static_cast<std::uint32_t>(reflection.ConstantBuffers.size()),
	    .InputElementOffset = static_cast<std::uint32_t>(tables.inputElements.size()),
	    .InputElementCount = static_cast<std::uint32_t>(reflection.InputElements.size()),
	    .PushConstantRangeOffset = static_cast<std::uint32_t>(tables.pushConstantRanges.size()),
	    .PushConstantRangeCount = static_cast<std::uint32_t>(reflection.PushConstants.size()),
	    .SpecializationConstantOffset = static_cast<std::uint32_t>(tables.specializationConstants.size()),
	    .SpecializationConstantCount = static_cast<std::uint32_t>(reflection.SpecializationConstants.size()),
	    .ThreadGroupSize = {reflection.ThreadGroupSize[0], reflection.ThreadGroupSize[1], reflection.ThreadGroupSize[2]},
	    .EntryFlags = reflection.EntryFlags,
	    .WaveSize = reflection.WaveSize};
	for (const ShaderReflectionConstantBuffer& cb : reflection.ConstantBuffers)
	{
		const auto nameEntry = stringTable.Add(cb.Name);
		const std::uint32_t memberOffset = static_cast<std::uint32_t>(tables.constantBufferMembers.size());

		for (const ShaderReflectionConstantBufferMember& member : cb.Members)
		{
			const auto memberNameEntry = stringTable.Add(member.Name);

			tables.constantBufferMembers.push_back(
			    CookedShaderConstantBufferMemberRecord{
			        .NameOffsetInBytes = memberNameEntry.OffsetInBytes,
			        .NameSizeInBytes = memberNameEntry.SizeInBytes,
			        .OffsetInBytes = member.OffsetInBytes,
			        .SizeInBytes = member.SizeInBytes,
			        .ArrayCount = member.ArrayCount,
			        .ArrayStrideInBytes = member.ArrayStrideInBytes,
			        .ScalarType = member.ScalarType,
			        .RowCount = member.RowCount,
			        .ColumnCount = member.ColumnCount});
		}

		tables.constantBuffers.push_back(
		    CookedShaderConstantBufferRecord{
		        .NameOffsetInBytes = nameEntry.OffsetInBytes,
		        .NameSizeInBytes = nameEntry.SizeInBytes,
		        .MemberOffset = memberOffset,
		        .MemberCount = static_cast<std::uint32_t>(cb.Members.size()),
		        .SizeInBytes = cb.SizeInBytes});
	}

	for (const ShaderReflectionResourceBinding& binding : reflection.Bindings)
	{
		const auto nameEntry = stringTable.Add(binding.Name);
		const auto localBufferIndex = binding.ConstantBufferIndex;
		const auto bufferIndex = localBufferIndex == kCookedShaderReflectionInvalidIndex ? localBufferIndex : record.ConstantBufferOffset + localBufferIndex;

		tables.resourceBindings.push_back(
		    CookedShaderResourceBindingRecord{
		        .NameOffsetInBytes = nameEntry.OffsetInBytes,
		        .NameSizeInBytes = nameEntry.SizeInBytes,
		        .Kind = binding.Kind,
		        .Dimension = binding.Dimension,
		        .IsReadOnly = binding.bIsReadOnly ? std::uint8_t{1} : std::uint8_t{0},
		        .Set = binding.Set,
		        .Slot = binding.Slot,
		        .ArrayCount = binding.ArrayCount,
		        .SizeInBytes = binding.SizeInBytes,
		        .ConstantBufferIndex = bufferIndex});
	}

	for (const ShaderReflectionInputElement& element : reflection.InputElements)
	{
		const auto semanticEntry = stringTable.Add(element.Semantic);

		tables.inputElements.push_back(
		    CookedShaderInputElementRecord{
		        .SemanticOffsetInBytes = semanticEntry.OffsetInBytes,
		        .SemanticSizeInBytes = semanticEntry.SizeInBytes,
		        .SemanticIndex = element.SemanticIndex,
		        .Location = element.Location,
		        .ScalarType = element.ScalarType,
		        .ComponentCount = element.ComponentCount});
	}

	for (const ShaderReflectionPushConstantRange& range : reflection.PushConstants)
	{
		tables.pushConstantRanges.push_back(CookedShaderPushConstantRangeRecord{.OffsetInBytes = range.OffsetInBytes, .SizeInBytes = range.SizeInBytes, .VisibilityMask = range.VisibilityMask});
	}

	for (const ShaderReflectionSpecializationConstant& spec : reflection.SpecializationConstants)
	{
		const auto nameEntry = stringTable.Add(spec.Name);

		tables.specializationConstants.push_back(
		    CookedShaderSpecializationConstantRecord{
		        .NameOffsetInBytes = nameEntry.OffsetInBytes,
		        .NameSizeInBytes = nameEntry.SizeInBytes,
		        .ConstantId = spec.ConstantId,
		        .DefaultValueBits = spec.DefaultValueBits,
		        .ScalarType = spec.ScalarType});
	}
	tables.reflectionRecords.push_back(record);
}

static void RemapString(const GlobalShaderMap& map, Strings::StringTableBuilder& strings, std::uint32_t& offset, std::uint32_t& size)
{
	const auto name = strings.Add(map.ResolveString({offset, size}));
	offset = name.OffsetInBytes;
	size = name.SizeInBytes;
}

template <typename Record, typename Remap> static void AppendRecords(std::span<const Record> source, std::uint32_t& offset, std::uint32_t count, std::vector<Record>& destination, Remap remap)
{
	const auto records = source.subspan(offset, count);
	offset = static_cast<std::uint32_t>(destination.size());
	for (Record record : records)
	{
		remap(record);
		destination.push_back(record);
	}
}

void AppendShaderReflection(const GlobalShaderMap& map, const GlobalShaderMapEntry& entry, Strings::StringTableBuilder& strings, ShaderReflectionTables& tables)
{
	auto reflection = map.GetReflection(entry);
	const auto remapName = [&](auto& record)
	{
		RemapString(map, strings, record.NameOffsetInBytes, record.NameSizeInBytes);
	};
	const auto oldBufferOffset = reflection.ConstantBufferOffset;
	AppendRecords(
	    map.GetConstantBuffers(),
	    reflection.ConstantBufferOffset,
	    reflection.ConstantBufferCount,
	    tables.constantBuffers,
	    [&](CookedShaderConstantBufferRecord& buffer)
	    {
		    remapName(buffer);
		    AppendRecords(map.GetConstantBufferMembers(), buffer.MemberOffset, buffer.MemberCount, tables.constantBufferMembers, remapName);
	    });
	AppendRecords(
	    map.GetResourceBindings(),
	    reflection.ResourceBindingOffset,
	    reflection.ResourceBindingCount,
	    tables.resourceBindings,
	    [&](CookedShaderResourceBindingRecord& resource)
	    {
		    remapName(resource);
		    if (resource.ConstantBufferIndex != kCookedShaderReflectionInvalidIndex)
		    {
			    resource.ConstantBufferIndex = reflection.ConstantBufferOffset + (resource.ConstantBufferIndex - oldBufferOffset);
		    }
	    });
	AppendRecords(
	    map.GetInputElements(),
	    reflection.InputElementOffset,
	    reflection.InputElementCount,
	    tables.inputElements,
	    [&](CookedShaderInputElementRecord& input) { RemapString(map, strings, input.SemanticOffsetInBytes, input.SemanticSizeInBytes); });

	const auto pushConstants = map.GetPushConstantRanges().subspan(reflection.PushConstantRangeOffset, reflection.PushConstantRangeCount);
	reflection.PushConstantRangeOffset = static_cast<std::uint32_t>(tables.pushConstantRanges.size());
	tables.pushConstantRanges.insert(tables.pushConstantRanges.end(), pushConstants.begin(), pushConstants.end());
	AppendRecords(map.GetSpecializationConstants(), reflection.SpecializationConstantOffset, reflection.SpecializationConstantCount, tables.specializationConstants, remapName);
	tables.reflectionRecords.push_back(reflection);
}
