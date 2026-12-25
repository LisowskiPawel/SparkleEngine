#include "SceneCooker/Public/CookedSceneGenerationWriter.h"

#include "SceneCooker/Public/CookedSceneBuild.h"
#include "WriteOzzArchive.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "MaterialCooker/Public/MaterialCooker.h"

#include <limits>

static void WriteCookedMesh(const ImportedMeshGeometry& geometry, SceneMeshKind kind, const std::filesystem::path& outputPath)
{
	constexpr auto countLimit = (std::numeric_limits<std::uint32_t>::max)();
	if (geometry.vertices.size() > countLimit || geometry.indices.size() > countLimit || geometry.skinInfluences.size() > countLimit)
	{
		throw Diagnostics::Error("Mesh stream exceeds the cooked mesh count limit.");
	}

	const Assets::CookedMeshAssetHeader header{
		.vertexCount = static_cast<std::uint32_t>(geometry.vertices.size()),
		.indexCount = static_cast<std::uint32_t>(geometry.indices.size()),
		.skinInfluenceCount = static_cast<std::uint32_t>(geometry.skinInfluences.size()),
		.assetKind = kind
	};
	if (!Assets::MeasureCookedMesh(header))
	{
		throw Diagnostics::Error("Mesh streams do not match the cooked geometry layout.");
	}

	Files::WriteBinaryFile(outputPath, header, geometry.vertices, geometry.indices, geometry.skinInfluences);
}

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher)
{
	Assets::ValidateCookedSceneManifest(build.manifest);
	const auto& meshes = build.meshPrimitives;
	const auto& references = build.manifest.meshAssetReferences;
	if (meshes.size() != references.size())
	{
		throw Diagnostics::Error("Cooked scene mesh references do not match its prepared primitives.");
	}
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const auto& reference = references[index];
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId);
		const auto output = publisher.StageFile(path);
		WriteCookedMesh(meshes[index].geometry, reference.meshAssetKind, output.StagedPath);
	}
	for (const auto& asset : build.materialAssets)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Material, asset.assetId);
		const auto output = publisher.StageFile(path);
		MaterialCooker::WriteMaterialAsset(asset, output.StagedPath);
	}
	for (const auto& asset : build.skeletonAssets)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Skeleton, asset.assetId);
		const auto output = publisher.StageFile(path);
		WriteCookedSkeleton(asset, output.StagedPath);
	}
	for (const auto& asset : build.animationAssets)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Animation, asset.assetId);
		const auto output = publisher.StageFile(path);
		WriteCookedAnimation(asset, output.StagedPath);
	}

	const auto manifestPath = Paths::CookedSceneAsset(sceneAsset);
	const auto manifest = publisher.StageFile(manifestPath);
	Assets::WriteCookedSceneManifest(manifest.StagedPath, build.manifest);
}
