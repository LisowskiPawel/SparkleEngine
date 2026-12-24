#pragma once

#include "Compiler/Output/ShaderReflection.h"
#include "Contracts/ShaderContractCatalog.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <set>
#include <string>
#include <vector>

struct ShaderCookSettings;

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
