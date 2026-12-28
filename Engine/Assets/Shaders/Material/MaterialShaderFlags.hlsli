// Material flag bits shared by the C++ renderer and the shaders.

#pragma once

namespace MaterialShaderFlags
{
	static const unsigned int DoubleSided = 1u << 0u;
	static const unsigned int Refractive = 1u << 1u;
}
