#pragma once

#include "SourceImporters/Public/Types/ImportedGeometry.h"

struct cgltf_primitive;
struct ImportedMaterial;

namespace GltfMeshGeometryExtractor
{
	ImportedMeshGeometry ExtractMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material);
}
