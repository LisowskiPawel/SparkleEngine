// Extracts the renderable geometry of one glTF primitive.

#pragma once

#include "SourceImporters/Public/Types/ImportedGeometry.h"

struct cgltf_primitive;
struct ImportedMaterial;

ImportedMeshGeometry ExtractGltfMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material);
