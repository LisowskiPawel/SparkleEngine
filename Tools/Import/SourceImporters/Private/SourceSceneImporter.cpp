// Imports a source scene file in the format its publisher ships.

#include "SourceImporters/Public/SourceSceneImporter.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Assimp/AssimpImporter.h"
#include "Gltf/GltfImporter.h"

#include <format>

std::filesystem::path EmbeddedImageDirectory()
{
	return Filesystem::GetCookedAssetRootPath().parent_path() / "Intermediate" / "EmbeddedImages";
}

static bool HasSupportedContent(const ImportedScene& scene) noexcept
{
	if (scene.meshPrimitives.empty() != scene.meshInstances.empty())
	{
		return false;
	}

	const bool bGeometryOrCamera = !scene.meshPrimitives.empty() || !scene.cameras.empty();
	const bool bLightOrAnimation = !scene.lights.empty() || scene.animation.has_value();
	return bGeometryOrCamera || bLightOrAnimation;
}

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation)
{
	const std::wstring extension = Paths::GetLowercaseExtension(filePath);
	const bool bGltf = extension == L".gltf" || extension == L".glb";
	const bool bAssimp = extension == L".fbx" || extension == L".obj";
	if (!bGltf && !bAssimp)
	{
		throw Diagnostics::Error(
			std::format("No source scene importer supports extension '{}' for '{}'.", extension.empty() ? std::string("<none>") : Strings::ToNarrow(extension), filePath.string()));
	}
	if (bAssimp && requiredAnimation)
	{
		throw Diagnostics::Error(std::format("Assimp source '{}' cannot provide a required skeletal animation.", filePath.string()));
	}

	auto scene = bGltf ? ImportGltfScene(filePath, requiredAnimation) : ImportAssimpScene(filePath);
	if (!HasSupportedContent(scene))
	{
		throw Diagnostics::Error(std::format("Source '{}' produced incomplete mesh content or no supported scene content.", filePath.string()));
	}
	return scene;
}
