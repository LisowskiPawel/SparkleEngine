// Ties the lighting visualization shader to its shader source.

#include "Passes/Visualization/LightingVisualizationShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(LightingVisualizationCS, "/Engine/Passes/Visualization/LightingVisualization.hlsl", "main", Compute);
