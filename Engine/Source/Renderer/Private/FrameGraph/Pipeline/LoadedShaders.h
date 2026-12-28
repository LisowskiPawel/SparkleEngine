// One load of the cooked shaders, checked against the shaders this build registers and against what the device can run.

#pragma once

#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

struct RhiCapabilities;
struct ShaderRegistrationDesc;

class LoadedShaders final
{
public:
	// Throws when the cooked shaders are missing or do not match the registered ones.
	explicit LoadedShaders(const RhiCapabilities& capabilities);

	// Resolved shaders point into the loaded files.
	LoadedShaders(const LoadedShaders&) = delete;
	LoadedShaders& operator=(const LoadedShaders&) = delete;
	LoadedShaders(LoadedShaders&&) = delete;
	LoadedShaders& operator=(LoadedShaders&&) = delete;

	// Throws when the device cannot run the shader.
	ResolvedShader Resolve(const ShaderRegistrationDesc& registration) const;

private:
	void ValidateEntry(const ShaderRegistrationDesc& registration) const;

	const RhiCapabilities& m_capabilities;
	ShaderTarget m_target;
	CookedShaderLibrary m_library;
	GlobalShaderMap m_map;
};
