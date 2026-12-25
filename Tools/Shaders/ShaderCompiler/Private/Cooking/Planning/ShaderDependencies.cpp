#include "Cooking/Planning/ShaderDependencies.h"

#include "Assets/Public/Publication/FileSetPublication.h"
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
		const Files::FileSetReadScope publication(shaderRoot);
		const auto path = GetShaderDependenciesPath(shaderRoot);
		const auto text = Files::ReadFileText(path);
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
