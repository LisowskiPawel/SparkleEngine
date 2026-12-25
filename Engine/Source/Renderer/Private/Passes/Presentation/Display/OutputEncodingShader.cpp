// Ties the output encoding shader to its shader source.

#include "Passes/Presentation/Display/OutputEncodingShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(OutputEncodingCS, "/Engine/Passes/Presentation/Display/OutputEncoding.hlsl", "main", Compute);
