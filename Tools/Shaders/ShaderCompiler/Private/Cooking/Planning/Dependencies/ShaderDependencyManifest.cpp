#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"

#include "Contracts/ShaderContractCatalog.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Files/FileUtils.h"

#include <algorithm>
#include <format>
#include <iomanip>
#include <sstream>
#include <string_view>
#include <utility>

static constexpr std::string_view kShaderDependencyManifestHeader = "SparkleShaderDependencies";

static void NormalizeDependencies(ShaderTypeId shaderType, ShaderDependencyRecord& record)
{
	if (shaderType == 0 || record.ShaderTypeName.empty() || record.VirtualSourcePath.empty())
	{
		throw Diagnostics::Error("Shader dependency metadata contains an incomplete shader record.");
	}

	auto& paths = record.VirtualDependencies;
	std::ranges::sort(paths);
	const auto duplicates = std::ranges::unique(paths);
	paths.erase(duplicates.begin(), duplicates.end());
	if (!std::ranges::binary_search(paths, record.VirtualSourcePath))
	{
		throw Diagnostics::Error(std::format("Shader dependency metadata for '{}' omits its root virtual source '{}'.", record.ShaderTypeName, record.VirtualSourcePath));
	}
}

ShaderDependencyManifest ShaderDependencyManifest::Read(const std::filesystem::path& path)
{
	const Files::FileSetReadScope publication(path.parent_path());
	std::vector<std::uint8_t> bytes;
	std::string fileError;
	if (!Files::TryReadAllBytes(path, bytes, fileError))
	{
		throw Diagnostics::Error("Changed shader cooking requires valid dependency metadata. Run ShaderCompiler cook to rebuild all shaders. " + fileError);
	}

	std::istringstream input{std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size())};
	std::string header;
	std::getline(input, header);
	if (header.ends_with('\r'))
	{
		header.pop_back();
	}
	if (header != kShaderDependencyManifestHeader)
	{
		throw Diagnostics::Error("Shader dependency metadata is invalid. Run ShaderCompiler cook to rebuild all shaders.");
	}

	ShaderDependencyManifest manifest;
	std::string line;
	while (std::getline(input, line))
	{
		if (line.empty())
		{
			continue;
		}

		std::istringstream lineInput(line);
		std::string kind;
		lineInput >> kind;
		if (kind == "shader")
		{
			ShaderTypeId shaderType = 0;
			ShaderDependencyRecord record;
			lineInput >> std::hex >> shaderType >> std::quoted(record.ShaderTypeName) >> std::quoted(record.VirtualSourcePath);
			lineInput >> std::ws;
			if (!lineInput || !lineInput.eof() || shaderType == 0 || !manifest.m_records.try_emplace(shaderType, std::move(record)).second)
			{
				throw Diagnostics::Error("Shader dependency metadata contains an invalid or duplicate shader record. Run ShaderCompiler cook.");
			}
			continue;
		}

		if (kind == "dependency")
		{
			ShaderTypeId shaderType = 0;
			std::string virtualPath;
			lineInput >> std::hex >> shaderType >> std::quoted(virtualPath);
			lineInput >> std::ws;
			const auto record = manifest.m_records.find(shaderType);
			if (!lineInput || !lineInput.eof() || record == manifest.m_records.end())
			{
				throw Diagnostics::Error("Shader dependency metadata contains an orphan dependency. Run ShaderCompiler cook.");
			}
			record->second.VirtualDependencies.push_back(std::move(virtualPath));
			continue;
		}

		// Older manifests also stored a reverse index derived from the forward dependencies.
		if (kind == "reverse")
		{
			continue;
		}

		throw Diagnostics::Error("Shader dependency metadata contains an unknown record. Run ShaderCompiler cook.");
	}

	for (auto& [shaderType, record] : manifest.m_records)
	{
		NormalizeDependencies(shaderType, record);
	}
	return manifest;
}

std::optional<ShaderDependencyManifest> ShaderDependencyManifest::ReadForUpdate(const std::filesystem::path& path)
{
	std::error_code errorCode;
	const bool bExists = std::filesystem::exists(path, errorCode);
	if (errorCode)
	{
		throw Diagnostics::Error(std::format("Failed to inspect shader dependency metadata '{}': {}", path.string(), errorCode.message()));
	}
	if (!bExists)
	{
		return std::nullopt;
	}
	return Read(path);
}

void ShaderDependencyManifest::Write(const ShaderDependencyManifest& manifest, const std::filesystem::path& path)
{
	auto output = Files::OpenBinaryOutput(path);

	output << kShaderDependencyManifestHeader << "\r\n";
	for (const auto& [shaderType, record] : manifest.m_records)
	{
		output << "shader " << std::hex << shaderType << ' ' << std::quoted(record.ShaderTypeName) << ' ' << std::quoted(record.VirtualSourcePath) << "\r\n";
		for (const std::string& dependency : record.VirtualDependencies)
		{
			output << "dependency " << std::hex << shaderType << ' ' << std::quoted(dependency) << "\r\n";
		}
	}
	Files::CloseBinaryOutput(output, path);
}

std::unordered_set<ShaderTypeId> ShaderDependencyManifest::SelectAffectedShaderTypes(std::span<const std::string> changedVirtualPaths) const
{
	std::unordered_set<std::string> changed(changedVirtualPaths.begin(), changedVirtualPaths.end());
	std::unordered_set<ShaderTypeId> affected;
	for (const auto& [shaderType, record] : m_records)
	{
		const bool bDependencyChanged = std::ranges::any_of(record.VirtualDependencies, [&changed](const std::string& path) { return changed.contains(path); });
		if (bDependencyChanged)
		{
			affected.insert(shaderType);
		}
	}
	return affected;
}

void ShaderDependencyManifest::Replace(ShaderTypeId shaderType, ShaderDependencyRecord record)
{
	NormalizeDependencies(shaderType, record);
	m_records.insert_or_assign(shaderType, std::move(record));
}

std::size_t ShaderDependencyManifest::ReconcileCatalog(std::span<const ShaderContract> catalog)
{
	const auto removed = std::erase_if(
	    m_records,
	    [catalog](const std::pair<const ShaderTypeId, ShaderDependencyRecord>& row) { return !std::ranges::binary_search(catalog, row.first, {}, &ShaderContract::shaderTypeId); });
	if (m_records.size() != catalog.size())
	{
		throw Diagnostics::Error("Shader dependency metadata does not cover the current registered catalog. Run ShaderCompiler cook to rebuild all shaders.");
	}
	return removed;
}
