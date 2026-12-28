// The unit of work in a shader cook: what one compile is asked for, what it yields and how it is identified.

#pragma once

#include "Compiler/ShaderReflection.h"
#include "Contracts/ShaderContractCatalog.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <set>
#include <string>
#include <vector>

struct ShaderCookSettings;
class ShaderSourceSnapshot;

// DXIL keeps its authored registers. SPIR-V descriptors move to one binding number per declared identity.
struct ShaderDescriptorBinding final
{
	std::string Name;
	std::uint32_t Binding = 0;
};

// A job borrows its shader contract and cook settings from the cook plan.
struct ShaderCompileJob final
{
	const ShaderContract& Shader;
	const ShaderCookSettings& Settings;
	ShaderTarget Target;
	std::vector<ShaderDescriptorBinding> DescriptorBindings;
	std::string Source;
};

struct ShaderCompileResult final
{
	std::vector<std::uint8_t> Bytecode;
	ShaderReflection Reflection;
	std::set<std::string> Dependencies;
	std::uint64_t InputHash = 0;

	// Debug cooks also keep the evidence exported beside the runtime shaders.
	std::vector<std::uint8_t> Symbols;
	std::string SymbolName;
	std::string Disassembly;
	std::string CompilerOutput;
};

std::string DescribeShaderCompileJob(const ShaderCompileJob& job);

// Everything the compiler receives besides the source. The compile identity hashes these arguments.
std::vector<std::string> BuildDxcArguments(const ShaderCompileJob& job);

// Independent jobs may run on separate threads.
ShaderCompileResult CompileShader(const ShaderCompileJob& job, ShaderSourceSnapshot& sources);

// Identifies everything that shaped one compile: its arguments, bindings and every source file it reached.
std::uint64_t HashShaderInputs(const ShaderCompileJob& job, const ShaderCompileResult& result, ShaderSourceSnapshot& sources, std::uint64_t compilerVersion);
