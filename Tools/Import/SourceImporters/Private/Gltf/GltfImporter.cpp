#include "PCH.h"

#include "Gltf/GltfImporter.h"

#include "Gltf/GltfCameraImporter.h"
#include "Gltf/Animation/GltfAnimationImporter.h"
#include "Gltf/GltfScene.h"
#include "Gltf/Geometry/GltfGeometryImporter.h"
#include "Gltf/GltfLightImporter.h"
#include "Gltf/Materials/GltfMaterialImporter.h"
#include "Gltf/Materials/GltfMaterialVariantImporter.h"

#include <cgltf.h>

ImportedScene ImportGltfScene(const std::filesystem::path& filePath)
{
	ImportedScene importedScene;
	const GltfScene scene(filePath, importedScene.sourceFiles);
	const cgltf_data& data = scene.GetData();

	GltfCameraImporter::ImportCameras(data, importedScene);
	GltfLightImporter::ImportLights(data, importedScene);

	const std::filesystem::path sourceDirectory = filePath.parent_path();
	importedScene.materials.reserve(data.materials_count);
	GltfMaterialImporter::ImportMaterials(data, sourceDirectory, importedScene);
	GltfMaterialVariantImporter::ImportMaterialVariants(data, importedScene);

	const std::size_t importedMeshInstanceCount = GltfGeometryImporter::CountImportedMeshInstances(data);
	importedScene.meshPrimitives.reserve(data.meshes_count);
	importedScene.meshInstances.reserve(importedMeshInstanceCount);
	importedScene.meshInstanceGroups.reserve(data.nodes_count);
	GltfGeometryImporter::ImportGeometry(data, importedScene);
	GltfAnimationImporter::ImportAnimations(data, importedScene);

	return importedScene;
}
