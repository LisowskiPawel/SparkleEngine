// Pairs a shader type with its cooked code and reflection for one target.

#include "RHI/Public/Shaders/ResolvedShader.h"

#include "RHI/Public/Shaders/GlobalShaderMap.h"

ResolvedShader ResolvedShader::Resolve(const GlobalShaderMap& map, const CookedShaderLibrary& library, ShaderTypeId shaderType, ShaderTarget target) noexcept
{
	const GlobalShaderMapEntry* const entry = map.GetCookHash() == library.GetCookHash() ? map.Find(shaderType, target) : nullptr;
	const CookedShaderCodeRecord* const code = entry != nullptr ? library.Find(entry->CodeHash) : nullptr;
	return ResolvedShader{.Map = &map, .Library = &library, .Entry = entry, .Code = code};
}

bool ResolvedShader::IsValid() const noexcept
{
	return Map != nullptr && Library != nullptr && Entry != nullptr && Code != nullptr;
}

ShaderBytecode ResolvedShader::GetBytecode() const noexcept
{
	return IsValid() ? Library->GetBytecode(*Code) : ShaderBytecode{};
}
