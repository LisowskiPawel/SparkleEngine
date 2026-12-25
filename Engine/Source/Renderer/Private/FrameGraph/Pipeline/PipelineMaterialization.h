#pragma once

#include "RHI/Public/Shaders/ResolvedShader.h"

#include <memory>
#include <span>

class ShaderParameterLayout;
class RhiBindingLayout;
class DynamicRhi;
struct ShaderRegistrationDesc;

namespace PipelineMaterialization
{
	// Throws when the active shader map lacks the shader or the backend cannot run it.
	ResolvedShader ResolveShader(
		DynamicRhi& rhi,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		const ShaderRegistrationDesc& registration,
		ShaderTarget target);

	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(
		DynamicRhi& rhi,
		const ShaderParameterLayout& parameterLayout,
		std::span<const ResolvedShader> shaders,
		bool bAllowInputAssemblerInputLayout,
		const wchar_t* debugName);
}
