#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

inline constexpr std::string_view kShaderCompilerName = "dxc";

struct ShaderCompilerInputFile final
{
	std::string Name;
	std::string Sha256;
};

// The loaded modules that determine generated code. The executable is first.
struct ShaderCompilerToolchain final
{
	std::uint64_t Version = 0;
	std::vector<ShaderCompilerInputFile> Files;
};

ShaderCompilerToolchain ReadShaderCompilerToolchain();
