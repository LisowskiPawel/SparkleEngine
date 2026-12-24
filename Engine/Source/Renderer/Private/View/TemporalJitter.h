#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <DirectXMath.h>
#include <cstdint>

DirectX::XMFLOAT2 GenerateHaltonJitterNdc(RenderViewportExtent extent, std::uint64_t frameId) noexcept;
