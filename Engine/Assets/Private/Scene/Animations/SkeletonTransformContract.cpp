#include "Assets/Public/Scene/Animations/SkeletonTransformContract.h"

#include <cmath>
#include <cstddef>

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
		DirectX::XMFLOAT4X4 actualValues;
		DirectX::XMFLOAT4X4 expectedValues;
		DirectX::XMStoreFloat4x4(&actualValues, actual);
		DirectX::XMStoreFloat4x4(&expectedValues, expected);
		for (std::size_t row = 0; row < 4; ++row)
		{
			for (std::size_t column = 0; column < 4; ++column)
			{
				const float reference = expectedValues.m[row][column];
				const float difference = std::abs(actualValues.m[row][column] - reference);
				const float tolerance = absoluteTolerance + relativeTolerance * std::abs(reference);
				if (!std::isfinite(difference) || !(difference <= tolerance))
				{
					return false;
				}
			}
		}
		return true;
	}
}
