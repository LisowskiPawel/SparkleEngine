// The shader types the renderer draws with, for tools that cook them without starting a renderer.

#pragma once

#include "RHI/Public/Shaders/GlobalShader.h"
#include "Renderer/Public/RendererAPI.h"

#include <span>

// Each shader type registers itself while this module loads, so a tool that asks here is a tool that has loaded them all.
SPARKLE_RENDERER_API std::span<const ShaderRegistrationDesc> GetRendererShaderTypes() noexcept;
