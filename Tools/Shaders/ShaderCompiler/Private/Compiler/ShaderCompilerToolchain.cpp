#include "Compiler/ShaderCompilerToolchain.h"

#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Paths/ExecutablePaths.h"

ShaderCompilerToolchain ReadShaderCompilerToolchain()
{
	ShaderCompilerToolchain toolchain;
	std::string identity;
	const auto executable = Filesystem::GetExecutablePath();
	for (const auto& name : {executable.filename().generic_string(), std::string("dxcompiler.dll"), std::string("SPIRV-Tools-shared.dll")})
	{
		const auto& file = toolchain.Files.emplace_back(name, Hash::Sha256Hex(executable.parent_path() / name));
		identity += file.Name + file.Sha256;
	}
	toolchain.Version = Hash::Fnv1a64(identity);
	return toolchain;
}
