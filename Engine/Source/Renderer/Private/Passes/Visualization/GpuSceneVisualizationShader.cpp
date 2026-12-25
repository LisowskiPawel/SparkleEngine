// Ties the GPU scene visualization shader to its shader source.

#include "Passes/Visualization/GpuSceneVisualizationShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(GpuSceneVisualizationCS, "/Engine/Passes/Visualization/GpuSceneVisualization.hlsl", "main", Compute);
