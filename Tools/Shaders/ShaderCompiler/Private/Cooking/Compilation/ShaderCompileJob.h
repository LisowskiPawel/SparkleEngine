#pragma once

#include "Compiler/ShaderCompileRequest.h"
#include "Compiler/Output/ShaderReflection.h"
#include "Compiler/Output/ShaderDebugArtifactSet.h"

#include <vector>

using ShaderCompileInputHash = std::uint64_t;

struct PreparedShaderSource;

struct ShaderCompileJob final
{
	bool HasSameCompilerInput(const ShaderCompileJob& other) const noexcept;

	ShaderCompileRequest Request;
	const PreparedShaderSource& Source;
	std::uint64_t BackendVersion = 0;
	std::uint64_t RequestHash = 0;
	ShaderCompileInputHash InputHash = 0;

	// Publication destination in the selected catalog, excluded from compiler-input identity.
	std::size_t ShaderIndex = 0;
};

struct ShaderCompileResult final
{
	std::vector<std::uint8_t> Bytecode;
	ShaderReflection Reflection;
	ShaderDebugArtifactSet DebugArtifacts;
};
