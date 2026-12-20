#include "Levels/CookedLevelReadiness.h"

#include "ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Level/LevelDocument.h"

#include <fstream>

namespace SparkleLauncher
{
	static bool HasPreparedMesh(const std::filesystem::path& cooked, const Assets::CookedSceneMeshAssetRef& reference)
	{
		std::ifstream mesh(Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId, cooked), std::ios::binary | std::ios::ate);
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
		const Files::FileSetReadScope publication(cooked);
		const auto manifest = publication.Map(Paths::CookedSceneAsset(sceneAsset, cooked));
		Files::BinarySpanReader reader(manifest.GetBytes());
		const auto header = reader.Read<Assets::CookedSceneManifestHeader>();
		if (Assets::MeasureCookedSceneManifest(header) != manifest.GetBytes().size())
		{
			return false;
		}
		for (std::uint32_t index = 0; index < header.meshAssetReferenceCount; ++index)
		{
			if (!HasPreparedMesh(cooked, reader.Read<Assets::CookedSceneMeshAssetRef>()))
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
			return HasPreparedSceneArtifacts(cooked, description.sceneAsset);
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
	}
}
