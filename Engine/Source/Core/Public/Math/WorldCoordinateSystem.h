// The world coordinate convention: which axes point right, up and forward.

#pragma once

#include <DirectXMath.h>

namespace WorldCoordinates
{
	inline constexpr DirectX::XMFLOAT3 kRight{1.0f, 0.0f, 0.0f};
	inline constexpr DirectX::XMFLOAT3 kUp{0.0f, 1.0f, 0.0f};
	inline constexpr DirectX::XMFLOAT3 kForward{0.0f, 0.0f, 1.0f};
}
