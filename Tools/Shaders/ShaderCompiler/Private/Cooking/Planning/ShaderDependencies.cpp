// Remembers which source files each shader reached, so a later cook can select shaders by changed file.

#include "Cooking/Planning/ShaderDependencies.h"

#include "Core/Public/Files/DirectoryReadLock.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <nlohmann/json.hpp>

#include <format>
#include <span>

std::filesystem::path GetShaderDependenciesPath(const std::filesystem::path& shaderRoot)
{
	return shaderRoot / "ShaderDependencies.sdep";
}

ShaderDependencies ReadShaderDependencies(const std::filesystem::path& shaderRoot)
{
	try
	{
		const Files::DirectoryReadLock lock(shaderRoot);
		const std::filesystem::path path = GetShaderDependenciesPath(shaderRoot);
		const std::string text = Files::ReadFileText(path);
		return nlohmann::json::parse(text).get<ShaderDependencies>();
	}
	catch (const std::exception& error)
	{
		throw Diagnostics::Error(std::format("Selected shader cooking requires valid dependency metadata. Run ShaderCompiler cook to rebuild all shaders. {}", error.what()));
	}
}

void WriteShaderDependencies(const std::filesystem::path& path, const ShaderDependencies& dependencies)
{
	const std::string text = nlohmann::json(dependencies).dump(1, '\t');
	Files::WriteFileBytes(path, std::as_bytes(std::span(text)));
}
