#pragma once

namespace RenderViewMode
{
	static const uint GBufferDiffuse = 2u;
	static const uint GBufferWorldNormal = 3u;
	static const uint GBufferWorldTangent = 4u;
	static const uint GBufferRoughness = 5u;
	static const uint GBufferMetallic = 6u;
	static const uint GBufferEmissive = 7u;
	static const uint GBufferAmbientOcclusion = 8u;
	static const uint GBufferSubsurfaceColor = 9u;
	static const uint GBufferSubsurfaceStrength = 10u;
	static const uint DirectDiffuse = 11u;
	static const uint DirectSpecular = 12u;
	static const uint DirectSubsurface = 13u;
	static const uint IndirectDiffuse = 14u;
	static const uint IndirectSpecular = 15u;
}
