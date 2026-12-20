#pragma once

#include "RHI/Public/Shaders/ShaderMap.h"

#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>

struct ShaderContract;

struct ShaderDependencyRecord final
{
	std::string ShaderTypeName;
	std::string VirtualSourcePath;
	std::vector<std::string> VirtualDependencies;
};

class ShaderDependencyManifest final
{
public:
	static ShaderDependencyManifest Read(const std::filesystem::path& path);
	static std::optional<ShaderDependencyManifest> ReadForUpdate(const std::filesystem::path& path);
	static void Write(const ShaderDependencyManifest& manifest, const std::filesystem::path& path);

	std::unordered_set<ShaderTypeId> SelectAffectedShaderTypes(std::span<const std::string> changedVirtualPaths) const;
	void Replace(ShaderTypeId shaderType, ShaderDependencyRecord record);
	std::size_t ReconcileCatalog(std::span<const ShaderContract> catalog);

private:
	std::map<ShaderTypeId, ShaderDependencyRecord> m_records;
};
