// Ties the GBuffer visualization shader to its shader source.

#include "Passes/Visualization/GBufferVisualizationShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(GBufferVisualizationCS, "/Engine/Passes/Visualization/GBufferVisualization.hlsl", "main", Compute);
