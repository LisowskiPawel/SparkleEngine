#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <DirectXMath.h>

namespace SkeletonTransformContract
{
	SPARKLE_ASSETS_API bool IsFiniteAndInvertible(const DirectX::XMFLOAT4X4& matrix, float epsilon = 1.0e-8f) noexcept;
	SPARKLE_ASSETS_API bool MatricesNear(DirectX::FXMMATRIX actual, DirectX::CXMMATRIX expected, float absoluteTolerance = 2.0e-3f, float relativeTolerance = 0.0f) noexcept;
}
