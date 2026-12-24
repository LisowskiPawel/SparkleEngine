#include "Assets/Public/Scene/Animations/SkeletonTransformContract.h"

#include <cmath>

namespace SkeletonTransformContract
{
	bool IsFiniteAndInvertible(const DirectX::XMFLOAT4X4& matrix, float epsilon) noexcept
	{
		const auto transform = DirectX::XMLoadFloat4x4(&matrix);
		if (DirectX::XMMatrixIsNaN(transform) || DirectX::XMMatrixIsInfinite(transform))
		{
			return false;
		}
		DirectX::XMVECTOR determinant;
		DirectX::XMMatrixInverse(&determinant, transform);
		const float value = DirectX::XMVectorGetX(determinant);
		return std::isfinite(value) && std::abs(value) > epsilon;
	}

	bool MatricesNear(DirectX::FXMMATRIX actual, DirectX::CXMMATRIX expected, float absoluteTolerance, float relativeTolerance) noexcept
	{
		const auto absolute = DirectX::XMVectorReplicate(absoluteTolerance);
		const auto relative = DirectX::XMVectorReplicate(relativeTolerance);
		for (std::size_t row = 0; row < 4; ++row)
		{
			const auto difference = DirectX::XMVectorAbs(DirectX::XMVectorSubtract(actual.r[row], expected.r[row]));
			const auto tolerance = DirectX::XMVectorMultiplyAdd(DirectX::XMVectorAbs(expected.r[row]), relative, absolute);
			// The comparison also rejects NaN.
			if (DirectX::XMVector4IsInfinite(difference) || !DirectX::XMVector4LessOrEqual(difference, tolerance))
			{
				return false;
			}
		}
		return true;
	}
}
