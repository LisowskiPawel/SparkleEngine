// Texture flag bits of a material, shared by the C++ renderer and the shaders.

#pragma once

namespace MaterialTextureFlags
{
#ifdef __cplusplus
	using FlagBits = unsigned int;
#else
	typedef uint FlagBits;
#endif

	static const FlagBits RgbNormal = 1u << 16u;
}
