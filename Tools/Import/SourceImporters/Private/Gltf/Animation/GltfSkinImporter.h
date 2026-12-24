#pragma once

#include "SourceImporters/Public/Types/ImportedScene.h"

struct cgltf_accessor;
struct cgltf_data;
struct cgltf_skin;

namespace GltfSkinImporter
{
	ImportedSkeletonIndex ImportSkeleton(const cgltf_data& data, const cgltf_skin& skin, ImportedScene& importedScene);
	VertexSkinInfluence ReadSkinInfluence(const cgltf_accessor* const (&joints)[2], const cgltf_accessor* const (&weights)[2], std::size_t vertexIndex);
}
