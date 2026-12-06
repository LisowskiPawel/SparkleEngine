#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

struct cgltf_node;

class GltfCoordinateConverter final
{
public:
	static DirectX::XMMATRIX ComputeNodeLocalTransform(const cgltf_node* node);
	static DirectX::XMMATRIX ComputeNodeWorldTransform(const cgltf_node* node);
	static DirectX::XMMATRIX ConvertMatrix(DirectX::FXMMATRIX sourceRowMatrix) noexcept;
	static DirectX::XMFLOAT3 ConvertSpatialVector(const DirectX::XMFLOAT3& value) noexcept;
	static DirectX::XMFLOAT4 ConvertTangentFrame(const DirectX::XMFLOAT4& value) noexcept;
	static DirectX::XMFLOAT4 ConvertRotationComponents(const DirectX::XMFLOAT4& value) noexcept;
	static DirectX::XMMATRIX ComputeCameraOrLightWorldTransform(const cgltf_node& node);
	static void ConvertTriangleWinding(std::vector<std::uint32_t>& indices) noexcept;
	static DirectX::XMFLOAT3 TransformDirection(DirectX::FXMMATRIX transform, const DirectX::XMFLOAT3& localDirection) noexcept;

private:
	static DirectX::XMMATRIX LoadSourceMatrix(const float (&values)[16]) noexcept;
};
