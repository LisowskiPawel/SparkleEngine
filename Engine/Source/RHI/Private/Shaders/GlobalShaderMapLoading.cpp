// Opens a cooked shader map and rejects one that does not belong to the code library beside it.

#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/MappedFile.h"

#include <format>

GlobalShaderMap GlobalShaderMap::Open(const std::filesystem::path& path, const CookedShaderLibrary& library)
{
	const Files::MappedFile file(path);
	GlobalShaderMap map;
	Files::BinarySpanReader reader(file.GetBytes());
	const auto header = reader.Read<GlobalShaderMapHeader>();
	const bool bHasExpectedLayout = header.HasExpectedLayout();
	if (!bHasExpectedLayout)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Invalid global shader map header in '{}'. Recook shaders for this build.", pathText);
		throw Diagnostics::Error(message);
	}

	const bool bHashMismatch = header.CookHash == 0 || header.CookHash != library.GetCookHash();
	if (bHashMismatch)
	{
		throw Diagnostics::Error("Global shader map and cooked shader library come from different cooks.");
	}

	const bool bMeasureGlobalShaderMapDiffers = MeasureGlobalShaderMap(header) != file.GetBytes().size();
	if (bMeasureGlobalShaderMapDiffers)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Global shader map '{}' does not match its declared byte count.", pathText);
		throw Diagnostics::Error(message);
	}

	map.m_cookHash = header.CookHash;
	map.m_entries = reader.ReadArray<GlobalShaderMapEntry>(header.EntryCount);
	map.m_reflectionRecords = reader.ReadArray<CookedShaderReflectionRecord>(header.ReflectionRecordCount);
	map.m_resourceBindings = reader.ReadArray<CookedShaderResourceBindingRecord>(header.ResourceBindingRecordCount);
	map.m_stringTable = reader.ReadArray<std::uint8_t>(header.StringTableSizeInBytes);
	map.ValidateEntries(library);
	return map;
}
