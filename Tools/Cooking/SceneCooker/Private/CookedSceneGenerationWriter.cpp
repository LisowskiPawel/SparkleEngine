#include "CookedSceneGenerationWriter.h"

#include "CookedSceneBuild.h"
#include "WriteOzzArchive.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "MaterialCooker.h"

#include <limits>
#include <vector>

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
	    .assetKind = kind};
	if (!Assets::MeasureCookedMesh(header))
	{
		throw Diagnostics::Error("Mesh streams do not match the cooked geometry layout.");
	}

	Files::WriteBinaryFile(outputPath, header, geometry.vertices, geometry.indices, geometry.skinInfluences);
}

std::vector<Files::FilePublication> CookedSceneGenerationWriter::Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher)
{
	Assets::ValidateCookedSceneManifest(build.manifest);
	const auto& meshes = build.outputs.meshPrimitives;
	const auto& references = build.manifest.meshAssetReferences;
	if (meshes.size() != references.size())
	{
		throw Diagnostics::Error("Cooked scene mesh references do not match its prepared primitives.");
	}
	std::vector<Files::FilePublication> products;
	const auto stage = [&](const std::filesystem::path& output) -> const std::filesystem::path&
	{
		return products.emplace_back(publisher.StageFile(output)).StagedPath;
	};
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const auto& reference = references[index];
		const auto& output = stage(Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId));
		WriteCookedMesh(meshes[index].geometry, reference.meshAssetKind, output);
	}
	for (const auto& asset : build.outputs.materialAssets)
	{
		MaterialCooker::WriteMaterialAsset(asset, stage(Paths::CookedResource(Paths::CookedResourceKind::Material, asset.assetId)));
	}
	for (const auto& asset : build.outputs.skeletonAssets)
	{
		WriteCookedSkeleton(asset, stage(Paths::CookedResource(Paths::CookedResourceKind::Skeleton, asset.assetId)));
	}
	for (const auto& asset : build.outputs.animationAssets)
	{
		WriteCookedAnimation(asset, stage(Paths::CookedResource(Paths::CookedResourceKind::Animation, asset.assetId)));
	}
	Assets::WriteCookedSceneManifest(stage(Paths::CookedSceneAsset(sceneAsset)), build.manifest);
	return products;
}
