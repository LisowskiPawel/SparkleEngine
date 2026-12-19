#include "Levels/CookedLevelReadiness.h"

#include "ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Level/LevelDocument.h"

#include <fstream>

namespace SparkleLauncher
{
	static bool HasPreparedMesh(const std::filesystem::path& meshes, const Assets::CookedSceneMeshAssetRef& reference)
	{
		std::ifstream mesh(meshes / (Formatting::FormatHexUInt64(reference.meshAssetId) + ".smsh"), std::ios::binary | std::ios::ate);
		const std::streamoff actualBytes = mesh.tellg();
		Assets::CookedMeshAssetHeader header{};
		const bool bReadHeader = static_cast<bool>(mesh.seekg(0).read(reinterpret_cast<char*>(&header), sizeof(header)));
		if (!bReadHeader || header.assetKind != reference.meshAssetKind)
		{
			return false;
		}
		return actualBytes >= 0 && Assets::MeasureCookedMesh(header) == static_cast<std::uint64_t>(actualBytes);
	}

	static bool HasPreparedSceneArtifacts(const std::filesystem::path& cooked, const std::filesystem::path& sceneAsset)
	{
		auto manifestPath = cooked / "SceneManifests" / sceneAsset;
		manifestPath += ".sscn";
		std::ifstream manifest(manifestPath, std::ios::binary | std::ios::ate);
		const std::streamoff actualBytes = manifest.tellg();
		Assets::CookedSceneManifestHeader header{};
		const bool bReadHeader = static_cast<bool>(manifest.seekg(0).read(reinterpret_cast<char*>(&header), sizeof(header)));
		const bool bMeasured = actualBytes >= 0 && Assets::MeasureCookedSceneManifest(header) == static_cast<std::uint64_t>(actualBytes);
		if (!bReadHeader || !bMeasured)
		{
			return false;
		}
		const auto meshes = cooked / "Meshes";
		for (std::uint32_t index = 0; index < header.meshAssetReferenceCount; ++index)
		{
			Assets::CookedSceneMeshAssetRef reference{};
			if (!manifest.read(reinterpret_cast<char*>(&reference), sizeof(reference)) || !HasPreparedMesh(meshes, reference))
			{
				return false;
			}
		}
		return true;
	}

	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level)
	{
		if (level.id == "Empty")
		{
			return true;
		}

		try
		{
			const auto description = LevelParsing::ReadLevelDescription(level.sourcePath);
			if (description.sceneAsset.empty())
			{
				return true;
			}
			const Files::FileSetReadScope publication(cooked);
			return HasPreparedSceneArtifacts(cooked, description.sceneAsset);
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
	}
}
