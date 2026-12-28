// Pairs a shader type with its cooked code and reflection for one target.

#include "RHI/Public/Shaders/ResolvedShader.h"

#include "RHI/Public/Shaders/GlobalShaderMap.h"

ResolvedShader ResolvedShader::Resolve(const GlobalShaderMap& map, const CookedShaderLibrary& library, ShaderTypeId shaderType, ShaderTarget target) noexcept
{
	const GlobalShaderMapEntry* const entry = map.GetCookHash() == library.GetCookHash() ? map.Find(shaderType, target) : nullptr;
	const CookedShaderCodeRecord* const code = entry != nullptr ? library.Find(entry->CodeHash) : nullptr;
	auto resolvedShader = ResolvedShader{.Map = &map, .Library = &library, .Entry = entry, .Code = code};
	return resolvedShader;
}

bool ResolvedShader::IsValid() const noexcept
{
	const bool bHasLibrary = Map != nullptr && Library != nullptr;
	const bool bHasCode = Entry != nullptr && Code != nullptr;
	const bool bValid = bHasLibrary && bHasCode;
	return bValid;
}

ShaderBytecode ResolvedShader::GetBytecode() const noexcept
{
	const auto bytecode = IsValid() ? Library->GetBytecode(*Code) : ShaderBytecode{};
	return bytecode;
}
