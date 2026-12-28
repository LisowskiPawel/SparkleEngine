// Imports a source scene file in the format its publisher ships.

#include "SourceImporters/Public/SourceSceneImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Assimp/AssimpImporter.h"
#include "Gltf/GltfImporter.h"

#include <format>

static bool HasSupportedContent(const ImportedScene& scene) noexcept
{
	const bool bMeshPrimitivesEmptyDiffers = scene.MeshPrimitives.empty() != scene.MeshInstances.empty();
	if (bMeshPrimitivesEmptyDiffers)
	{
		return false;
	}

	const bool bGeometryOrCamera = !scene.MeshPrimitives.empty() || !scene.Cameras.empty();
	const bool bLightOrAnimation = !scene.Lights.empty() || scene.Animation.has_value();
	const bool bSupportedContent = bGeometryOrCamera || bLightOrAnimation;
	return bSupportedContent;
}

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, const SceneImportSettings& settings)
{
	const std::wstring extension = Paths::GetLowercaseExtension(filePath);
	const bool bGltf = extension == L".gltf" || extension == L".glb";
	const bool bAssimp = extension == L".fbx" || extension == L".obj";
	const bool bUnsupportedFormat = !bGltf && !bAssimp;
	if (bUnsupportedFormat)
	{
		const std::string type = extension.empty() ? "<none>" : Strings::ToNarrow(extension);
		const auto filePathText = filePath.string();
		const std::string message = std::format("No source scene importer supports extension '{}' for '{}'.", type, filePathText);
		throw Diagnostics::Error(message);
	}

	const bool bUnsupportedAnimation = bAssimp && settings.RequiredAnimation;
	if (bUnsupportedAnimation)
	{
		const auto filePathText = filePath.string();
		const std::string message = std::format("Assimp source '{}' cannot provide a required skeletal animation.", filePathText);
		throw Diagnostics::Error(message);
	}

	const bool bHasImportOverrides = settings.bSpecularTextureIsOrm || settings.bNormalMapYDown;
	const bool bUnsupportedOverrides = bGltf && bHasImportOverrides;
	if (bUnsupportedOverrides)
	{
		const auto filePathText = filePath.string();
		const std::string message = std::format("glTF source '{}' defines its own texture conventions.", filePathText);
		throw Diagnostics::Error(message);
	}

	auto scene = bGltf ? ImportGltfScene(filePath, settings.RequiredAnimation) : ImportAssimpScene(filePath, settings);
	const bool bHasSupportedContent = HasSupportedContent(scene);
	if (!bHasSupportedContent)
	{
		const auto filePathText = filePath.string();
		const std::string message = std::format("Source '{}' produced incomplete mesh content or no supported scene content.", filePathText);
		throw Diagnostics::Error(message);
	}

	return scene;
}
