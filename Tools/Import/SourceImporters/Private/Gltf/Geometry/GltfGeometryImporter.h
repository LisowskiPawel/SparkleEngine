// Imports glTF mesh primitives and the instances that place them.

#pragma once

struct cgltf_data;
struct ImportedScene;

void ImportGltfGeometry(const cgltf_data& data, ImportedScene& importedScene);
