// World-space bounds of a mesh instance, as visibility tests need them.

#include "Scene/Preparation/RenderMeshWorldBounds.h"
#include "Scene/MeshDraw.h"

#include <algorithm>
#include <array>
#include <span>

static std::array<DirectX::XMFLOAT3, 8> BuildBoundsCorners(const MeshDrawGeometry& geometry) noexcept
{
	return {
		DirectX::XMFLOAT3{geometry.LocalBoundsMin.x, geometry.LocalBoundsMin.y, geometry.LocalBoundsMin.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMax.x, geometry.LocalBoundsMin.y, geometry.LocalBoundsMin.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMin.x, geometry.LocalBoundsMax.y, geometry.LocalBoundsMin.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMax.x, geometry.LocalBoundsMax.y, geometry.LocalBoundsMin.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMin.x, geometry.LocalBoundsMin.y, geometry.LocalBoundsMax.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMax.x, geometry.LocalBoundsMin.y, geometry.LocalBoundsMax.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMin.x, geometry.LocalBoundsMax.y, geometry.LocalBoundsMax.z},
		DirectX::XMFLOAT3{geometry.LocalBoundsMax.x, geometry.LocalBoundsMax.y, geometry.LocalBoundsMax.z}
	};
}

static DirectX::XMFLOAT3 TransformPoint(const DirectX::XMFLOAT3& point, DirectX::FXMMATRIX worldMatrix) noexcept
{
	const DirectX::XMVECTOR localPoint = DirectX::XMLoadFloat3(&point);
	const DirectX::XMVECTOR worldPoint = DirectX::XMVector3TransformCoord(localPoint, worldMatrix);
	DirectX::XMFLOAT3 transformed;
	DirectX::XMStoreFloat3(&transformed, worldPoint);
	return transformed;
}

void RenderMeshWorldBounds::Expand(const DirectX::XMFLOAT3& point) noexcept
{
	Min.x = (std::min)(Min.x, point.x);
	Min.y = (std::min)(Min.y, point.y);
	Min.z = (std::min)(Min.z, point.z);
	Max.x = (std::max)(Max.x, point.x);
	Max.y = (std::max)(Max.y, point.y);
	Max.z = (std::max)(Max.z, point.z);
}

RenderMeshWorldBounds RenderMeshWorldBounds::Transform(const MeshDrawGeometry& geometry, const DirectX::XMFLOAT4X4& worldMatrix) noexcept
{
	const DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&worldMatrix);
	const std::array<DirectX::XMFLOAT3, 8> corners = BuildBoundsCorners(geometry);

	const DirectX::XMFLOAT3 firstCorner = TransformPoint(corners.front(), world);
	RenderMeshWorldBounds bounds{.Min = firstCorner, .Max = firstCorner};
	const auto remainingCorners = std::span(corners).subspan(1);
	for (const DirectX::XMFLOAT3& corner : remainingCorners)
	{
		const DirectX::XMFLOAT3 worldCorner = TransformPoint(corner, world);
		bounds.Expand(worldCorner);
	}
	return bounds;
}
