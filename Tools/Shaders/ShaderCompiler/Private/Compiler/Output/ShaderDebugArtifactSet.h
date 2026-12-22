#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <filesystem>

struct ShaderCompileInvocation final
{
	std::vector<std::string> Arguments;
	std::filesystem::path WorkingDirectory;
	std::filesystem::path OutputDirectory;
	std::string CompilerOutput;
};

struct ShaderDebugArtifactSet final
{
	ShaderCompileInvocation Invocation;
	std::optional<ShaderCompileInvocation> PreprocessingInvocation;
	std::filesystem::path CompilerInputPath;
	std::string Disassembly;
	std::string PreprocessedSource;
	std::vector<std::uint8_t> Symbols;
	std::string SymbolName;
};
