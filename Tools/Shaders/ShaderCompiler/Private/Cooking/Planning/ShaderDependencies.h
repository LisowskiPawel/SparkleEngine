// Remembers which source files each shader reached, so a later cook can select shaders by changed file.

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>

// Virtual sources reached by each registered shader, keyed by shader name.
using ShaderDependencies = std::map<std::string, std::set<std::string>, std::less<>>;

ShaderDependencies ReadShaderDependencies(const std::filesystem::path& shaderRoot);
void WriteShaderDependencies(const std::filesystem::path& path, const ShaderDependencies& dependencies);
std::filesystem::path GetShaderDependenciesPath(const std::filesystem::path& shaderRoot);
