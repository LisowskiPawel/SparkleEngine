#pragma once

#include "Types/ImportedGeometry.h"

struct cgltf_primitive;

namespace GltfMeshGeometryExtractor
{
	ImportedMeshGeometry ExtractMeshGeometry(const cgltf_primitive& primitive);

}
