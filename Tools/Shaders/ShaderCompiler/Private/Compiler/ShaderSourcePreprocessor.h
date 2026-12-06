#pragma once

#include "Compiler/ShaderCompileRequest.h"

#include <cstdint>
#include <string>
#include <vector>

enum class ShaderSourceLinePaths : std::uint8_t
{
	Virtual,
	RootRelative,
};

struct ShaderSourceDependencies final
{
	std::uint64_t closureHash = 0;
	std::vector<std::string> virtualPaths;
};

ShaderSourceDependencies PrepareShaderSource(ShaderCompileRequest& request, ShaderSourceLinePaths linePaths);
