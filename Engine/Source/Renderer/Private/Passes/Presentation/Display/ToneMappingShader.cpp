// Ties the tone mapping shader to its shader source.

#include "Passes/Presentation/Display/ToneMappingShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(ToneMappingCS, "/Engine/Passes/Presentation/Display/ToneMapping.hlsl", "main", Compute);
