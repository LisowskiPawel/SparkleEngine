// The view modes the renderer can display, shared by the C++ renderer and the shaders.

#pragma once

#ifdef __cplusplus
enum class RenderViewMode : unsigned char
#else
enum class RenderViewMode : uint
#endif
{
	Lit = 0,
	Wireframe = 1,

	GBufferDiffuse = 2,
	GBufferWorldPixelNormal = 3,
	GBufferWorldVertexNormal = 17,
	GBufferWorldTangent = 4,
	GBufferRoughness = 5,
	GBufferMetallic = 6,
	GBufferEmissive = 7,
	GBufferAmbientOcclusion = 8,
	GBufferSubsurfaceColor = 9,
	GBufferSubsurfaceStrength = 10,

	DirectDiffuse = 11,
	DirectSpecular = 12,
	DirectSubsurface = 13,

	IndirectDiffuse = 14,
	IndirectSpecular = 15,

	GpuSceneInstances = 16,
	Count = 18
};
