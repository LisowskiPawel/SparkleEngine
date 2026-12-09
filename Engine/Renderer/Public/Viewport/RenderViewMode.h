#pragma once

#include <cstdint>

enum class RenderViewMode : std::uint8_t
{
	Lit = 0,
	Wireframe = 1,
	GBufferDiffuse = 2,
	GBufferWorldNormal = 3,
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
	Count = 17
};
