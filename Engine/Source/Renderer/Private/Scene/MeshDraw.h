// What the renderer needs to draw or trace one mesh instance.
#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <DirectXMath.h>
#include <cstdint>
#include <limits>

struct MeshDrawTransform final
{
	DirectX::XMFLOAT4X4 WorldMatrix = {};
	DirectX::XMFLOAT4X4 PreviousWorldMatrix = {};
};

struct MeshDrawSkinning final
{
	std::uint64_t SkeletonAssetId = 0;
	std::uint32_t JointMatrixOffset = (std::numeric_limits<std::uint32_t>::max)();
};

struct MeshDrawGeometry final
{
	SceneMeshKind MeshKind = SceneMeshKind::Static;
	GpuMeshHandle Mesh;
	DirectX::XMFLOAT3 LocalBoundsMin = {};
	DirectX::XMFLOAT3 LocalBoundsMax = {};
};

struct MeshDraw
{
	MeshDrawTransform Transform;
	std::uint32_t MaterialSlot = 0;
	MeshDrawSkinning Skinning;
	MeshDrawGeometry Geometry;
};
