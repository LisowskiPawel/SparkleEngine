#pragma once

#include "Core/Public/Math/MathUtils.h"
#include "Assets/Public/Scene/Meshes/MeshData.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"
#include "ImportedSkin.h"
#include "ImportedSceneIndices.h"

#include <DirectXMath.h>

#include <limits>
#include <string>
#include <vector>

struct ImportedMeshGeometry
{
	std::vector<VertexData> vertices;
	std::vector<std::uint32_t> indices;
	std::vector<VertexSkinInfluence> skinInfluences;

	bool HasSkinInfluences() const noexcept { return !skinInfluences.empty(); }
};

struct ImportedMeshPrimitive
{
	ImportedMeshGeometry geometry;
	std::uint32_t sourceMeshIndex = 0;
	std::uint32_t sourcePrimitiveIndex = 0;
	std::string sourceMeshName;
};

struct ImportedMeshInstance
{
	ImportedMeshPrimitiveIndex primitiveIndex = kInvalidImportedMeshPrimitiveIndex;
	ImportedMaterialIndex materialIndex = kInvalidImportedMaterialIndex;
	ImportedMeshInstanceGroupIndex groupIndex = kInvalidImportedMeshInstanceGroupIndex;
	ImportedSkeletonIndex skeletonIndex = kInvalidImportedSkeletonIndex;
	DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
	std::uint32_t sourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();

	bool HasPrimitiveBinding() const noexcept { return primitiveIndex != kInvalidImportedMeshPrimitiveIndex; }

	bool HasSkeletonBinding() const noexcept { return skeletonIndex != kInvalidImportedSkeletonIndex; }
};

struct ImportedMeshInstanceGroup
{
	ImportedMeshInstanceIndex firstInstanceIndex = kInvalidImportedMeshInstanceIndex;
	std::uint32_t instanceCount = 0;

	bool HasInstanceRange() const noexcept;
};
