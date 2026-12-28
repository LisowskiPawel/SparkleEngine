// The shader types the renderer draws with, for tools that cook them without starting a renderer.

#include "Renderer/Public/Shaders/RendererShaderTypes.h"

std::span<const ShaderRegistrationDesc> GetRendererShaderTypes() noexcept
{
	auto rendererShaderTypes = GlobalShaderRegistry::GetRegistrations();
	return rendererShaderTypes;
}
