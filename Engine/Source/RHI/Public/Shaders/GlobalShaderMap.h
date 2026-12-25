#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/ShaderBytecode.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

class SPARKLE_RHI_API CookedShaderLibrary final
{
public:
	CookedShaderLibrary() = default;

	static CookedShaderLibrary Open(const std::filesystem::path& path);

	std::uint64_t GetPublicationHash() const noexcept { return m_publicationHash; }

	std::span<const CookedShaderCodeRecord> GetRecords() const noexcept { return m_records; }

	const CookedShaderCodeRecord* Find(ShaderCodeHash codeHash) const noexcept;
	ShaderBytecode GetBytecode(const CookedShaderCodeRecord& record) const noexcept;

private:
	void ValidateCodeRecords() const;

	std::uint64_t m_publicationHash = 0;

	std::vector<CookedShaderCodeRecord> m_records;
	std::vector<std::uint8_t> m_codeBlob;
};

class SPARKLE_RHI_API GlobalShaderMap final
{
public:
	GlobalShaderMap() = default;

	static GlobalShaderMap Open(const std::filesystem::path& path, const CookedShaderLibrary& library);

	std::uint64_t GetPublicationHash() const noexcept { return m_publicationHash; }

	std::span<const GlobalShaderMapEntry> GetEntries() const noexcept { return m_entries; }

	const GlobalShaderMapEntry* Find(ShaderTypeId shaderType, ShaderTarget target) const noexcept;
	std::string_view ResolveString(ShaderMapStringRef ref) const noexcept;
	std::span<const CookedShaderResourceBindingRecord> GetResourceBindings(const GlobalShaderMapEntry& entry) const noexcept;

private:
	void ValidateEntries(const CookedShaderLibrary& library) const;
	void ValidateEntryMetadata(const GlobalShaderMapEntry& entry) const;

	std::uint64_t m_publicationHash = 0;

	std::vector<GlobalShaderMapEntry> m_entries;
	std::vector<CookedShaderReflectionRecord> m_reflectionRecords;
	std::vector<CookedShaderResourceBindingRecord> m_resourceBindings;
	std::vector<std::uint8_t> m_stringTable;
};
