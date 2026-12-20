#include "Shaders/GlobalShaderMap.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/FileUtils.h"

#include <format>
#include <string>

GlobalShaderMap GlobalShaderMap::Open(const std::filesystem::path& path, const CookedShaderLibrary& library)
{
	std::vector<std::uint8_t> fileBytes;
	std::string error;
	if (!Files::TryReadAllBytes(path, fileBytes, error))
	{
		throw Diagnostics::Error(error);
	}

	GlobalShaderMap map;
	map.ReadRecords(fileBytes, path, library);
	map.ValidateEntries(library);
	return map;
}

void GlobalShaderMap::ReadRecords(std::span<const std::uint8_t> fileBytes, const std::filesystem::path& path, const CookedShaderLibrary& library)
{
	Files::BinarySpanReader reader(fileBytes);
	m_header = reader.Read<decltype(m_header)>();
	if (m_header.Magic != kGlobalShaderMapMagic)
	{
		throw Diagnostics::Error(std::format("Invalid global shader map header in '{}'.", path.string()));
	}
	if (m_header.PublicationHash == 0 || m_header.PublicationHash != library.GetPublicationHash())
	{
		throw Diagnostics::Error("Global shader map and cooked shader library do not belong to the same publication.");
	}

	m_entries = reader.ReadArray<decltype(m_entries)::value_type>(m_header.EntryCount);
	m_bindingRecords = reader.ReadArray<decltype(m_bindingRecords)::value_type>(m_header.BindingRecordCount);
	m_reflectionRecords = reader.ReadArray<decltype(m_reflectionRecords)::value_type>(m_header.ReflectionRecordCount);
	m_resourceBindings = reader.ReadArray<decltype(m_resourceBindings)::value_type>(m_header.ResourceBindingRecordCount);
	m_constantBuffers = reader.ReadArray<decltype(m_constantBuffers)::value_type>(m_header.ConstantBufferRecordCount);
	m_constantBufferMembers = reader.ReadArray<decltype(m_constantBufferMembers)::value_type>(m_header.ConstantBufferMemberRecordCount);
	m_inputElements = reader.ReadArray<decltype(m_inputElements)::value_type>(m_header.InputElementRecordCount);
	m_pushConstantRanges = reader.ReadArray<decltype(m_pushConstantRanges)::value_type>(m_header.PushConstantRangeRecordCount);
	m_specializationConstants = reader.ReadArray<decltype(m_specializationConstants)::value_type>(m_header.SpecializationConstantRecordCount);
	m_stringTable = reader.ReadArray<decltype(m_stringTable)::value_type>(m_header.StringTableSizeInBytes);
	if (reader.GetRemainingByteCount() != 0)
	{
		throw Diagnostics::Error(std::format("Global shader map '{}' contains trailing bytes.", path.string()));
	}
}
