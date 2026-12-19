#pragma once

#include "Assets/Public/Scene/Meshes/MeshData.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

struct Mesh final
{
	MeshData Geometry;
	std::vector<VertexSkinInfluence> SkinInfluences;
	SceneMeshKind Kind = SceneMeshKind::Static;
};
