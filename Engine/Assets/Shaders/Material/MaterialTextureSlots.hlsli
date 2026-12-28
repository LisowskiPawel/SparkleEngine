// The texture slots of a material and the flag bit that marks each one present.

#pragma once

namespace MaterialTextures
{
	static const uint TextureSlotBaseColor = 0u;
	static const uint TextureSlotNormal = 1u;
	static const uint TextureSlotRoughness = 2u;
	static const uint TextureSlotMetallic = 3u;
	static const uint TextureSlotOcclusion = 4u;
	static const uint TextureSlotEmissive = 5u;
	static const uint TextureSlotSubsurfaceColor = 6u;
	static const uint TextureSlotSubsurfaceStrength = 7u;
	static const uint TextureSlotTransmission = 8u;
	static const uint TextureSlotCount = 9u;

	// The flag of a slot sits one bit above its index.
	bool HasTexture(uint textureFlags, uint textureSlot)
	{
		const bool bTexture = (textureFlags & (2u << textureSlot)) != 0u;
		return bTexture;
	}
}
