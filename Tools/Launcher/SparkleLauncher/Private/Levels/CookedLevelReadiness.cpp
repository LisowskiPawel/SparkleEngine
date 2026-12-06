#include "Levels/CookedLevelReadiness.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneCameraRecord.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneLightRecord.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneMetadataRecords.h"

#include <array>
#include <fstream>
#include <optional>
#include <string_view>
#include <system_error>
#include <utility>

namespace SparkleLauncher
{
	static std::optional<std::filesystem::path> ReadSceneAssetName(const std::filesystem::path& levelDocument)
	{
		std::ifstream input(levelDocument);
		std::array<char, 64 * 1024 + 2> buffer;
		std::filesystem::path sceneAsset;
		bool bInLevelSection = false;
		bool bHasName = false;
		while (input.getline(buffer.data(), buffer.size()))
		{
			const auto readBytes = static_cast<std::size_t>(input.gcount());
			const auto line = Strings::TrimAsciiWhitespace(std::string_view(buffer.data(), readBytes - (input.eof() ? 0 : 1)));
			if (line.find('\0') != std::string_view::npos)
			{
				return std::nullopt;
			}
			if (line.starts_with('[') && line.ends_with(']'))
			{
				if (bInLevelSection)
				{
					break;
				}
				bInLevelSection = line == "[Level]";
				continue;
			}
			std::string_view key;
			std::string_view value;
			if (!bInLevelSection || !Strings::TrySplitKeyValue(line, '=', key, value))
			{
				continue;
			}
			if (key == "Name")
			{
				bHasName = !Strings::UnquoteCopy(value).empty();
			}
			else if (key == "SceneAsset")
			{
				if (!sceneAsset.empty())
				{
					return std::nullopt;
				}
				sceneAsset = Strings::UnquoteCopy(value);
				if (!Paths::IsSceneAssetName(sceneAsset))
				{
					return std::nullopt;
				}
			}
		}
		return bHasName && !input.bad() && (input.eof() || !input.fail()) ? std::optional(std::move(sceneAsset)) : std::nullopt;
	}

	static bool HasPreparedMesh(const std::filesystem::path& meshes, const Assets::CookedSceneMeshAssetRef& reference)
	{
		std::ifstream mesh(meshes / (Formatting::FormatHexUInt64(reference.meshAssetId) + ".smsh"), std::ios::binary | std::ios::ate);
		const std::streamoff actualBytes = mesh.tellg();
		Assets::CookedMeshAssetHeader header{};
		const bool bReadHeader = static_cast<bool>(mesh.seekg(0).read(reinterpret_cast<char*>(&header), sizeof(header)));
		const bool bExpectedMesh = header.fileHeader.magic == Assets::kCookedMeshAssetMagic && header.assetKind == reference.meshAssetKind;
		if (!bReadHeader || !bExpectedMesh)
		{
			return false;
		}

		const bool bVertexStrideMatches = header.vertexStride == sizeof(Assets::CookedMeshVertex);
		const bool bIndexStrideMatches = header.indexStride == sizeof(std::uint32_t);
		if (!bVertexStrideMatches || !bIndexStrideMatches || header.skinInfluenceStride != sizeof(Assets::CookedMeshSkinInfluence))
		{
			return false;
		}
		const auto expectedBytes = sizeof(header) + sizeof(Assets::CookedMeshVertex) * header.vertexCount + sizeof(std::uint32_t) * header.indexCount
		    + sizeof(Assets::CookedMeshSkinInfluence) * header.skinInfluenceCount;
		return actualBytes == static_cast<std::streamoff>(expectedBytes);
	}

	static std::streamoff MeasureSceneManifest(const Assets::CookedSceneManifestHeader& header)
	{
		using namespace Assets;
		return static_cast<std::streamoff>(
		    sizeof(header) + sizeof(CookedSceneMeshAssetRef) * header.meshAssetReferenceCount + sizeof(CookedSceneMaterialAssetRef) * header.materialAssetReferenceCount
		    + sizeof(CookedSceneInstanceRecord) * header.instanceCount + sizeof(CookedSceneInstanceGroupRecord) * header.instanceGroupCount + sizeof(CookedSceneCameraRecord) * header.cameraCount
		    + sizeof(CookedSceneLightRecord) * header.lightCount + sizeof(CookedSceneSkeletonRef) * header.skeletonRefCount + sizeof(CookedAnimationReference) * header.animationRefCount
		    + sizeof(CookedSceneMaterialVariantRecord) * header.materialVariantCount + sizeof(CookedSceneMaterialVariantMappingRecord) * header.materialVariantMappingCount);
	}

	static bool HasPreparedSceneArtifacts(const std::filesystem::path& cooked, const std::filesystem::path& sceneAsset)
	{
		auto manifestPath = cooked / "SceneManifests" / sceneAsset;
		manifestPath += ".sscn";
		std::ifstream manifest(manifestPath, std::ios::binary | std::ios::ate);
		const std::streamoff actualBytes = manifest.tellg();
		Assets::CookedSceneManifestHeader header{};
		const bool bReadHeader = static_cast<bool>(manifest.seekg(0).read(reinterpret_cast<char*>(&header), sizeof(header)));
		if (!bReadHeader || header.fileHeader.magic != Assets::kCookedSceneManifestMagic)
		{
			return false;
		}
		if (actualBytes != MeasureSceneManifest(header))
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

	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const std::filesystem::path& levelDocument)
	{
		// An empty document path represents built-in Empty.
		if (levelDocument.empty())
		{
			return true;
		}

		std::error_code error;
		if (!std::filesystem::is_regular_file(levelDocument, error))
		{
			return false;
		}

		const auto sceneAsset = ReadSceneAssetName(levelDocument);
		if (!sceneAsset || sceneAsset->empty())
		{
			return sceneAsset.has_value();
		}
		try
		{
			const Files::FileSetReadScope publication(cooked);
			return HasPreparedSceneArtifacts(cooked, *sceneAsset);
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
	}
}
