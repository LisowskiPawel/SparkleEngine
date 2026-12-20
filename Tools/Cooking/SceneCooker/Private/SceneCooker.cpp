#include "SceneCooker.h"
#include "CookedSceneBuild.h"
#include "Animations/CookedAnimationAssetBuilder.h"
#include "MaterialCooker.h"
#include "Skeletons/CookedSceneSkeletonBuilder.h"
#include "ToolConsole.h"
#include "Types/ImportedScene.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

#include <algorithm>
#include <format>
#include <utility>

static void AppendMeshReferences(std::span<const ImportedMeshPrimitive> primitives, std::string_view sourceId, Assets::CookedSceneManifest& manifest)
{
	const auto total = primitives.size();
	manifest.meshAssetReferences.reserve(total);
	const auto reportEvery = (total + 9) / 10;
	for (std::size_t index = 0; index < total; ++index)
	{
		const auto& primitive = primitives[index];
		const auto key = std::string(sourceId) + "#mesh#" + std::to_string(index);
		const auto kind = primitive.geometry.HasSkinInfluences() ? SceneMeshKind::Skeletal : SceneMeshKind::Static;
		manifest.meshAssetReferences.push_back({Hash::Fnv1a64(key), kind});

		const auto prepared = manifest.meshAssetReferences.size();
		if (prepared % reportEvery == 0 || prepared == total)
		{
			auto name = primitive.sourceMeshName;
			std::ranges::replace_if(name, [](unsigned char character) { return character < ' ' || character == 127; }, ' ');
			auto message = std::format("Meshes prepared {}/{} | {} mesh {}.{}", prepared, total, sourceId, primitive.sourceMeshIndex, primitive.sourcePrimitiveIndex);
			if (!name.empty())
			{
				message += " " + name;
			}
			ToolConsole::Progress(message);
		}
	}
}

CookedSceneBuild SceneCooker::Build(ImportedScene&& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.sourceInstanceId = Hash::Fnv1a64(sourceId);
	if (build.sourceInstanceId == 0)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}
	AppendMeshReferences(importedScene.meshPrimitives, sourceId, build.manifest);
	build.outputs.materialAssets = MaterialCooker::BuildMaterialAssets(importedScene.materials, sourceId);
	build.manifest.materialAssetReferences.reserve(build.outputs.materialAssets.size());
	for (const CookedMaterialAssetBuild& materialAsset : build.outputs.materialAssets)
	{
		build.manifest.materialAssetReferences.push_back(materialAsset.assetId);
	}

	CookedSceneSkeletonBuilder::BuildSkeletons(importedScene, sourceId, build);
	CookedAnimationAssetBuilder::Build(importedScene, sourceId, build);
	for (auto& instance : importedScene.meshInstances)
	{
		instance.sourceInstanceId = build.sourceInstanceId;
	}
	build.manifest.instances = std::move(importedScene.meshInstances);
	build.manifest.instanceGroups = std::move(importedScene.meshInstanceGroups);
	build.outputs.meshPrimitives = std::move(importedScene.meshPrimitives);
	build.manifest.materialVariants = std::move(importedScene.materialVariants);
	build.manifest.materialVariantMappings = std::move(importedScene.materialVariantMappings);
	build.manifest.cameras = std::move(importedScene.cameras);
	build.manifest.lights = std::move(importedScene.lights);
	return build;
}
