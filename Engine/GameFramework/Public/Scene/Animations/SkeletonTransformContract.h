#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"

#include <DirectXMath.h>

namespace SkeletonTransformContract
{
	SPARKLE_ENGINE_API bool IsFinite(const DirectX::XMFLOAT4X4& matrix) noexcept;
	SPARKLE_ENGINE_API bool IsInvertible(const DirectX::XMFLOAT4X4& matrix, float epsilon = 1.0e-8f) noexcept;
	SPARKLE_ENGINE_API bool MatricesNear(DirectX::FXMMATRIX lhs, DirectX::CXMMATRIX rhs, float epsilon = 2.0e-3f) noexcept;
	SPARKLE_ENGINE_API bool SatisfiesBindInvariant(
	    const DirectX::XMFLOAT4X4& bindLocal,
	    const DirectX::XMFLOAT4X4& parentSpace,
	    const DirectX::XMFLOAT4X4* parentBindModel,
	    const DirectX::XMFLOAT4X4& bindModel) noexcept;
}
