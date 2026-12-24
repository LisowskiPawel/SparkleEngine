#pragma once

struct cgltf_data;
struct ImportedScene;

void ImportGltfMaterialVariants(const cgltf_data& data, ImportedScene& importedScene);
