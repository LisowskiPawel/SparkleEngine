// Converts glTF transforms and vectors from the source coordinate system to the engine's.

#include "Gltf/GltfImporter.h"

#include <cgltf.h>

namespace GltfCoordinateConverter
{
	DirectX::XMMATRIX ComputeNodeLocalTransform(const cgltf_node& node) noexcept
	{
		DirectX::XMFLOAT4X4 source;
		cgltf_node_transform_local(&node, &source._11);
		const auto sourceMatrix = DirectX::XMLoadFloat4x4(&source);
		auto nodeLocalTransform = ConvertMatrix(sourceMatrix);
		return nodeLocalTransform;
	}

	DirectX::XMMATRIX ComputeNodeWorldTransform(const cgltf_node& node) noexcept
	{
		DirectX::XMFLOAT4X4 source;
		cgltf_node_transform_world(&node, &source._11);
		const auto sourceMatrix = DirectX::XMLoadFloat4x4(&source);
		auto nodeWorldTransform = ConvertMatrix(sourceMatrix);
		return nodeWorldTransform;
	}

	DirectX::XMMATRIX ConvertMatrix(DirectX::FXMMATRIX sourceRowMatrix) noexcept
	{
		const DirectX::XMMATRIX sourceToEngine = DirectX::XMMatrixScaling(-1.0f, 1.0f, 1.0f);
		const auto matrix = sourceToEngine * sourceRowMatrix * sourceToEngine;
		return matrix;
	}

	DirectX::XMFLOAT3 ConvertSpatialVector(const DirectX::XMFLOAT3& value) noexcept
	{
		DirectX::XMFLOAT3 spatialVector = {-value.x, value.y, value.z};
		return spatialVector;
	}

	DirectX::XMFLOAT4 ConvertTangentFrame(const DirectX::XMFLOAT4& value) noexcept
	{
		DirectX::XMFLOAT4 tangentFrame = {-value.x, value.y, value.z, -value.w};
		return tangentFrame;
	}

	DirectX::XMFLOAT4 ConvertRotationComponents(const DirectX::XMFLOAT4& value) noexcept
	{
		DirectX::XMFLOAT4 rotationComponents = {value.x, -value.y, -value.z, value.w};
		return rotationComponents;
	}
}
