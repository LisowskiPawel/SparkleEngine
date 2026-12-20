#pragma once

struct cgltf_data;
struct ImportedScene;

namespace GltfGeometryImporter
{
	void ImportGeometry(const cgltf_data& data, ImportedScene& importedScene);
}
