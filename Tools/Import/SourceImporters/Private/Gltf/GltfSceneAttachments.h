#pragma once

struct cgltf_data;
struct ImportedScene;

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene);
