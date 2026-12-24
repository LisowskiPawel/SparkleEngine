#pragma once

#include <cstdint>
#include <string>
#include <vector>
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
	std::filesystem::path CompilerInputPath;
	std::string Disassembly;
	std::vector<std::uint8_t> Symbols;
	std::string SymbolName;
};
