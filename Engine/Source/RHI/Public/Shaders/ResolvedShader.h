// Pairs a shader type with its cooked code and reflection for one target.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/ShaderBytecode.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

class GlobalShaderMap;
class CookedShaderLibrary;

// The map and library must outlive this reference and any bytecode views obtained from it.
struct ResolvedShader final
{
	static SPARKLE_RHI_API ResolvedShader Resolve(const GlobalShaderMap& map, const CookedShaderLibrary& library, ShaderTypeId shaderType, ShaderTarget target) noexcept;

	const GlobalShaderMap* Map = nullptr;
	const CookedShaderLibrary* Library = nullptr;
	const GlobalShaderMapEntry* Entry = nullptr;
	const CookedShaderCodeRecord* Code = nullptr;

	SPARKLE_RHI_API bool IsValid() const noexcept;

	explicit operator bool() const noexcept
	{
		const bool bValid = IsValid();
		return bValid;
	}

	SPARKLE_RHI_API ShaderBytecode GetBytecode() const noexcept;
};
