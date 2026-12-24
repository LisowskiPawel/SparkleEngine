#pragma once

#include <DirectXMath.h>

struct cgltf_node;

namespace GltfCoordinateConverter
{
	DirectX::XMMATRIX ComputeNodeLocalTransform(const cgltf_node& node) noexcept;
	DirectX::XMMATRIX ComputeNodeWorldTransform(const cgltf_node& node) noexcept;
	DirectX::XMMATRIX ConvertMatrix(DirectX::FXMMATRIX sourceRowMatrix) noexcept;
	DirectX::XMFLOAT3 ConvertSpatialVector(const DirectX::XMFLOAT3& value) noexcept;
	DirectX::XMFLOAT4 ConvertTangentFrame(const DirectX::XMFLOAT4& value) noexcept;
	DirectX::XMFLOAT4 ConvertRotationComponents(const DirectX::XMFLOAT4& value) noexcept;
}
