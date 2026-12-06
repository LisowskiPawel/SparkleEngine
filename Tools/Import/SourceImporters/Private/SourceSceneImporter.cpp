#include "PCH.h"

#include "SourceSceneImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Fbx/FbxImporter.h"
#include "Gltf/GltfImporter.h"

#include <algorithm>
#include <array>
#include <format>
#include <string_view>

struct SourceSceneFormat final
{
	std::wstring_view Extension;
	std::string_view ImporterId;
	ImportedScene (*Import)(const std::filesystem::path&);
};

static constexpr std::array SourceSceneFormats = {
    SourceSceneFormat{L".gltf", "GltfImporter", ImportGltfScene},
    SourceSceneFormat{L".glb", "GltfImporter", ImportGltfScene},
    SourceSceneFormat{L".fbx", "FbxImporter", ImportFbxScene}};

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, std::optional<RequiredSourceAnimation> requiredAnimation)
{
	const std::wstring extension = Paths::GetLowercaseExtension(filePath);
	for (const SourceSceneFormat& format : SourceSceneFormats)
	{
		if (format.Extension == extension)
		{
			ImportedScene importedScene = format.Import(filePath);
			if (!importedScene.HasSupportedContent())
			{
				throw Diagnostics::Error(std::format("{} produced incomplete mesh content or no supported scene content.", format.ImporterId));
			}

			if (requiredAnimation)
			{
				const auto clip = std::ranges::find(importedScene.animations, requiredAnimation->sourceIndex, &ImportedAnimationClip::sourceAnimationIndex);
				if (clip == importedScene.animations.end() || clip->name != requiredAnimation->name)
				{
					const auto name = requiredAnimation->name.empty() ? std::string_view("<unnamed>") : requiredAnimation->name;
					throw Diagnostics::Error(std::format("Scene source '{}' did not import required animation '{}' at source index {}.", filePath.string(), name, requiredAnimation->sourceIndex));
				}
			}

			return importedScene;
		}
	}
	throw Diagnostics::Error(std::format("No source scene importer supports extension '{}' for '{}'.", extension.empty() ? std::string("<none>") : Strings::ToNarrow(extension), filePath.string()));
}
