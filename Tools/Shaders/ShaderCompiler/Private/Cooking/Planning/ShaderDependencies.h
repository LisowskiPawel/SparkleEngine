#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Virtual sources reached by each registered shader, keyed by shader name.
using ShaderDependencies = std::map<std::string, std::vector<std::string>, std::less<>>;

ShaderDependencies ReadShaderDependencies(const std::filesystem::path& shaderRoot);
void WriteShaderDependencies(const std::filesystem::path& path, const ShaderDependencies& dependencies);
std::filesystem::path GetShaderDependenciesPath(const std::filesystem::path& shaderRoot);
