// Gives access to the shader code that one cook wrote.

#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "Shaders/ShaderMapRanges.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FnvHash.h"

#include <algorithm>
#include <format>

using ShaderMapRanges::ContainsCode;

CookedShaderLibrary CookedShaderLibrary::Open(const std::filesystem::path& path)
{
	const Files::MappedFile file(path);
	CookedShaderLibrary library;
	Files::BinarySpanReader reader(file.GetBytes());
	const auto header = reader.Read<CookedShaderLibraryHeader>();
	if (header.Magic != kCookedShaderLibraryMagic)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Invalid cooked shader library header in '{}'.", pathText);
		throw Diagnostics::Error(message);
	}

	if (header.CookHash == 0)
	{
		throw Diagnostics::Error("Cooked shader library does not name the cook that wrote it.");
	}

	if (MeasureCookedShaderLibrary(header) != file.GetBytes().size())
	{
		const auto pathText = path.string();
		const std::string message = std::format("Cooked shader library '{}' does not match its declared byte count.", pathText);
		throw Diagnostics::Error(message);
	}

	library.m_cookHash = header.CookHash;
	library.m_records = reader.ReadArray<CookedShaderCodeRecord>(header.RecordCount);
	library.m_codeBlob = reader.ReadArray<std::uint8_t>(header.CodeBlobSizeInBytes);
	library.ValidateCodeRecords();
	return library;
}

void CookedShaderLibrary::ValidateCodeRecords() const
{
	ShaderCodeHash previousHash = 0;
	for (const CookedShaderCodeRecord& record : m_records)
	{
		const bool bOutOfOrder = previousHash != 0 && record.CodeHash <= previousHash;
		if (record.CodeHash == 0 || bOutOfOrder)
		{
			throw Diagnostics::Error("Cooked shader library index is not strictly ordered by unique code hash.");
		}
		if (!ContainsCode(m_codeBlob, record.Code))
		{
			throw Diagnostics::Error("Cooked shader library contains a truncated code record.");
		}

		const std::uint8_t* code = m_codeBlob.data() + record.Code.OffsetInBytes;
		if (Hash::Fnv1a64(code, record.Code.SizeInBytes) != record.CodeHash)
		{
			const auto hex = Formatting::FormatHexUInt64(record.CodeHash);
			const std::string message = std::format("Cooked shader library code hash {} does not match its bytes.", hex);
			throw Diagnostics::Error(message);
		}
		previousHash = record.CodeHash;
	}
}

const CookedShaderCodeRecord* CookedShaderLibrary::Find(ShaderCodeHash codeHash) const noexcept
{
	const auto found = std::lower_bound(m_records.begin(), m_records.end(), codeHash, [](const CookedShaderCodeRecord& record, ShaderCodeHash value) { return record.CodeHash < value; });
	return found != m_records.end() && found->CodeHash == codeHash ? &*found : nullptr;
}

ShaderBytecode CookedShaderLibrary::GetBytecode(const CookedShaderCodeRecord& record) const noexcept
{
	if (!ContainsCode(m_codeBlob, record.Code))
	{
		return {};
	}
	return ShaderBytecode{m_codeBlob.data() + record.Code.OffsetInBytes, record.Code.SizeInBytes};
}
