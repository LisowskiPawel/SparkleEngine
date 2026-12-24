#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/MappedFile.h"

#include <format>
#include <string>

GlobalShaderMap GlobalShaderMap::Open(const std::filesystem::path& path, const CookedShaderLibrary& library)
{
	const Files::MappedFile file(path);
	GlobalShaderMap map;
	Files::BinarySpanReader reader(file.GetBytes());
	const auto header = reader.Read<GlobalShaderMapHeader>();
	if (!header.HasExpectedLayout())
	{
		throw Diagnostics::Error(std::format("Invalid global shader map header in '{}'. Recook shaders for this build.", path.string()));
	}
	if (header.PublicationHash == 0 || header.PublicationHash != library.GetPublicationHash())
	{
		throw Diagnostics::Error("Global shader map and cooked shader library do not belong to the same publication.");
	}

	if (MeasureGlobalShaderMap(header) != file.GetBytes().size())
	{
		throw Diagnostics::Error(std::format("Global shader map '{}' does not match its declared byte count.", path.string()));
	}

	map.m_publicationHash = header.PublicationHash;
	map.m_entries = reader.ReadArray<GlobalShaderMapEntry>(header.EntryCount);
	map.m_reflectionRecords = reader.ReadArray<CookedShaderReflectionRecord>(header.ReflectionRecordCount);
	map.m_resourceBindings = reader.ReadArray<CookedShaderResourceBindingRecord>(header.ResourceBindingRecordCount);
	map.m_stringTable = reader.ReadArray<std::uint8_t>(header.StringTableSizeInBytes);
	map.ValidateEntries(library);
	return map;
}
