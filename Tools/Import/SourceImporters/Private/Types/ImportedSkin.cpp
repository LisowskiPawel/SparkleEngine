#include "PCH.h"

#include "Types/ImportedSkin.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cmath>

ImportedBindTransform DecomposeImportedBindTransform(DirectX::FXMMATRIX transform)
{
	DirectX::XMVECTOR scale;
	DirectX::XMVECTOR rotation;
	DirectX::XMVECTOR translation;
	const bool bDecomposed = DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform);
	const bool bValidRotation = bDecomposed && DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(rotation)) > 1.0e-8f;
	if (!bValidRotation)
	{
		throw Diagnostics::Error("Skeletal import cannot decompose a bind transform; bake the source rig.");
	}
	ImportedBindTransform local;
	const auto normalizedRotation = DirectX::XMQuaternionNormalize(rotation);
	DirectX::XMStoreFloat3(&local.translation, translation);
	DirectX::XMStoreFloat4(&local.rotation, normalizedRotation);
	DirectX::XMStoreFloat3(&local.scale, scale);
	const auto reconstructed = DirectX::XMMatrixAffineTransformation(scale, DirectX::XMVectorZero(), normalizedRotation, translation);
	DirectX::XMFLOAT4X4 matrix;
	DirectX::XMStoreFloat4x4(&matrix, transform);
	DirectX::XMFLOAT4X4 reconstructedValues;
	DirectX::XMStoreFloat4x4(&reconstructedValues, reconstructed);
	for (std::uint32_t row = 0; row < 4; ++row)
	{
		for (std::uint32_t column = 0; column < 4; ++column)
		{
			const float expected = matrix.m[row][column];
			const float error = std::abs(reconstructedValues.m[row][column] - expected);
			if (!std::isfinite(error) || error > 1.0e-5f + 1.0e-5f * std::abs(expected))
			{
				throw Diagnostics::Error("Skeletal import would lose shear or non-TRS bind data; bake the source transforms before export.");
			}
		}
	}
	const float components[] = {local.translation.x, local.translation.y, local.translation.z, local.scale.x, local.scale.y, local.scale.z};
	for (float component : components)
	{
		if (!std::isfinite(component) || std::abs(component) > 65504.0f)
		{
			throw Diagnostics::Error("Skeletal import bind transform exceeds the skeletal numeric range; rescale the source rig.");
		}
	}
	return local;
}

bool ImportedSkeleton::IsValid() const noexcept
{
	return !joints.empty();
}
