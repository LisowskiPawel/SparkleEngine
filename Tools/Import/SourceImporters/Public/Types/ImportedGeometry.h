#pragma once

#include "Assets/Public/Scene/Meshes/MeshData.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"

#include <cstdint>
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
