#pragma once

#include "RHI/Public/Samplers/RhiSamplerDesc.h"

inline constexpr RhiSamplerDesc kLinearSkySampler{
	.MipFilter = RhiSamplerMipFilter::None,
	.Address = {.U = RhiSamplerAddressMode::Wrap, .V = RhiSamplerAddressMode::Clamp, .W = RhiSamplerAddressMode::Clamp}
};
