// The identity of the compiler toolchain, so cooked shaders can be tied to the exact tools that produced them.

#include "Compiler/ShaderCompilerToolchain.h"

#include "Core/Public/Hash/FnvHash.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Paths/ExecutablePaths.h"

ShaderCompilerToolchain ReadShaderCompilerToolchain()
{
	ShaderCompilerToolchain toolchain;
	std::string identity;
	const std::filesystem::path executable = Filesystem::GetExecutablePath();
	for (const std::string& name : {executable.filename().generic_string(), std::string("dxcompiler.dll"), std::string("SPIRV-Tools-shared.dll")})
	{
		const std::string sha256 = Hash::Sha256Hex(executable.parent_path() / name);
		const ShaderCompilerInputFile& file = toolchain.Files.emplace_back(name, sha256);
		identity += file.Name + file.Sha256;
	}

	toolchain.Version = Hash::Fnv1a64(identity);
	return toolchain;
}
