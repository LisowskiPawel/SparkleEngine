// Answers whether the cooked content a level needs is present and usable, without loading it.

#include "Levels/CookedContentReadiness.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#include "ToolSupport/Public/ProjectLevelCatalog.h"

#include <algorithm>

using Paths::CookedResourceKind;

static bool CookedTexturesArePresent(const std::filesystem::path& textures)
{
	const Files::DirectoryReadLock lock(textures / "Defaults");
	return std::ranges::all_of(DefaultTexturePaths, [&textures](const char* texture) { return std::filesystem::is_regular_file(textures / texture); });
}

static bool CookedShadersArePresent(const std::filesystem::path& shaders, ShaderTarget target)
{
	const Files::DirectoryReadLock lock(shaders);
	const Files::MappedFile map = lock.Map(shaders / kGlobalShaderMapFileName);
	Files::BinarySpanReader reader(map.GetBytes());
	const GlobalShaderMapHeader header = reader.Read<GlobalShaderMapHeader>();
	if (!header.HasExpectedLayout())
	{
		return false;
	}
	for (std::uint32_t index = 0; index < header.EntryCount; ++index)
	{
		if (reader.Read<GlobalShaderMapEntry>().Target == target)
		{
			return true;
		}
	}
	return false;
}

static bool HasPreparedMesh(const Files::DirectoryReadLock& lock, const std::filesystem::path& cooked, const SceneMeshReference& reference)
{
	const std::filesystem::path meshPath = Paths::CookedResource(CookedResourceKind::Mesh, reference.meshAssetId, cooked);
	const Files::MappedFile mesh = lock.Map(meshPath);
	return Assets::IsCompleteMesh(mesh.GetBytes(), reference.meshAssetKind);
}

bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level)
{
	try
	{
		const std::filesystem::path sceneAsset = LevelParsing::ReadLevelDescription(level.sourcePath).sceneAsset;
		if (sceneAsset.empty())
		{
			return true;
		}
		const Files::DirectoryReadLock lock(cooked);
		const std::filesystem::path manifestPath = Paths::CookedSceneAsset(sceneAsset, cooked);
		const Files::MappedFile manifest = lock.Map(manifestPath);
		const SceneDesc scene = Assets::ReadScene(manifest.GetBytes());
		return std::ranges::all_of(scene.meshAssetReferences, [&lock, &cooked](const SceneMeshReference& reference) { return HasPreparedMesh(lock, cooked, reference); });
	}
	catch (const Diagnostics::Error&)
	{
		return false;
	}
}

bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi)
{
	const ShaderTarget target = GetRuntimeShaderTarget(graphicsApi == "vulkan" ? ShaderBinaryFormat::SpirV : ShaderBinaryFormat::Dxil);
	try
	{
		return CookedTexturesArePresent(cooked / "Textures") && CookedShadersArePresent(cooked / "Shaders", target);
	}
	catch (const Diagnostics::Error&)
	{
		return false;
	}
}
