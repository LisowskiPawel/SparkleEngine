// How the shaders sample the sky texture.

#pragma once

#include "RHI/Public/Resources/RhiSamplerDesc.h"

inline constexpr RhiSamplerDesc kLinearSkySampler{
	.MipFilter = RhiSamplerMipFilter::None,
	.Address = {.U = RhiSamplerAddressMode::Wrap, .V = RhiSamplerAddressMode::Clamp, .W = RhiSamplerAddressMode::Clamp}
};
