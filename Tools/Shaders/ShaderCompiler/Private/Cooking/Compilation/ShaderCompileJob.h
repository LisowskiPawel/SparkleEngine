#pragma once

#include "Compiler/Output/ShaderReflection.h"
#include "Contracts/ShaderContractCatalog.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <string>
#include <vector>

struct PreparedShaderSource;
struct ShaderCookSettings;

// DXIL keeps its authored registers. SPIR-V descriptors move to one binding number per declared identity.
struct ShaderDescriptorBinding final
{
	std::string Name;
	std::uint32_t Binding = 0;
};

// A job borrows its shader contract, cook settings and prepared source from the cook plan.
struct ShaderCompileJob final
{
	const ShaderContract& Shader;
	const ShaderCookSettings& Settings;
	const PreparedShaderSource& Source;
	ShaderTarget Target;
	std::vector<ShaderDescriptorBinding> DescriptorBindings;
	std::uint64_t InputHash = 0;
};

struct ShaderCompileResult final
{
	std::vector<std::uint8_t> Bytecode;
	ShaderReflection Reflection;

	// Debug cooks also keep the evidence exported beside the runtime shaders.
	std::vector<std::uint8_t> Symbols;
	std::string SymbolName;
	std::string Disassembly;
	std::string CompilerOutput;
};

std::string DescribeShaderCompileJob(const ShaderCompileJob& job);
