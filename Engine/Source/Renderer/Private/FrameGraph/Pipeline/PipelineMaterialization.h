#pragma once

#include "RHI/Public/Shaders/ResolvedShader.h"

#include <memory>
#include <span>

class PassParameterLayout;
class RhiBindingLayout;
class RenderHardwareInterface;
struct ShaderRegistrationDesc;

namespace PipelineMaterialization
{
	// Throws when the active shader map lacks the shader or the backend cannot run it.
	ResolvedShader ResolveShader(
		RenderHardwareInterface& renderHardwareInterface,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		const ShaderRegistrationDesc& registration,
		ShaderTarget target);

	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(
		RenderHardwareInterface& renderHardwareInterface,
		const PassParameterLayout& parameterLayout,
		std::span<const ResolvedShader> shaders,
		bool bAllowInputAssemblerInputLayout,
		const wchar_t* debugName);
}
