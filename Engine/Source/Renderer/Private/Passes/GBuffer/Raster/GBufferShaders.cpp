// Ties the GBuffer shaders to their shader sources.

#include "Passes/GBuffer/Raster/GBufferShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(GBufferPS, "/Engine/Passes/GBuffer/Raster/GBufferPS.hlsl", "main", Pixel);
IMPLEMENT_GLOBAL_SHADER(GBufferVS, "/Engine/Passes/GBuffer/Raster/GBufferVS.hlsl", "main", Vertex);
