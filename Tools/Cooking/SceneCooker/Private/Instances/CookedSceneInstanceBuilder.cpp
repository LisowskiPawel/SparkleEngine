#include "PCH.h"

#include "Instances/CookedSceneInstanceBuilder.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cstddef>
#include <cstdint>

namespace CookedSceneInstanceBuilder
{
	static Assets::CookedSceneInstanceGroupKind ToCookedInstanceGroupKind(ImportedMeshInstanceGroupKind groupKind) noexcept
	{
		switch (groupKind)
		{
			case ImportedMeshInstanceGroupKind::SharedMeshReference:
				return Assets::CookedSceneInstanceGroupKind::SharedMeshReference;
			case ImportedMeshInstanceGroupKind::AuthoredInstanceGroup:
				return Assets::CookedSceneInstanceGroupKind::AuthoredInstanceGroup;
			case ImportedMeshInstanceGroupKind::None:
			default:
				return Assets::CookedSceneInstanceGroupKind::None;
		}
	}

	static std::uint32_t ResolveMaterialAssetIndex(ImportedMaterialIndex materialIndex, std::size_t materialCount)
	{
		if (materialIndex == kInvalidImportedMaterialIndex)
		{
			return Assets::kInvalidCookedMaterialAssetIndex;
		}
		if (materialIndex >= materialCount)
		{
			throw Diagnostics::Error("Imported mesh material binding references an index outside the imported material set.");
		}
		return materialIndex;
	}

	void BuildInstances(const ImportedScene& importedScene, CookedSceneBuild& build)
	{
		build.manifest.instances.reserve(importedScene.meshInstances.size());
		build.manifest.instanceGroups.reserve(importedScene.meshInstanceGroups.size());

		for (std::size_t instanceIndex = 0; instanceIndex < importedScene.meshInstances.size(); ++instanceIndex)
		{
			const ImportedMeshInstance& importedInstance = importedScene.meshInstances[instanceIndex];
			if (!importedInstance.HasPrimitiveBinding() || importedInstance.primitiveIndex >= build.manifest.meshAssetReferences.size())
			{
				throw Diagnostics::Error("Imported mesh instance references a primitive index outside the cooked mesh asset set.");
			}

			const std::uint32_t materialAssetIndex = ResolveMaterialAssetIndex(importedInstance.materialIndex, build.manifest.materialAssetReferences.size());

			std::uint32_t groupIndex = Assets::kInvalidCookedSceneInstanceGroupIndex;
			if (importedInstance.groupIndex != kInvalidImportedMeshInstanceGroupIndex)
			{
				if (importedInstance.groupIndex >= importedScene.meshInstanceGroups.size())
				{
					throw Diagnostics::Error("Imported mesh instance references an instance group outside the imported group set.");
				}

				groupIndex = importedInstance.groupIndex;
			}

			std::uint32_t skeletonRefIndex = Assets::kInvalidCookedSceneSkeletonRefIndex;
			if (importedInstance.HasSkeletonBinding())
			{
				if (importedInstance.skeletonIndex >= build.manifest.skeletonRefs.size())
				{
					throw Diagnostics::Error("Imported mesh instance references a skeleton outside the cooked skeleton set.");
				}

				skeletonRefIndex = importedInstance.skeletonIndex;
			}

			build.manifest.instances.push_back(
			    Assets::CookedSceneInstanceRecord{
			        .sourceInstanceId = build.sourceInstanceId,
			        .meshAssetIndex = importedInstance.primitiveIndex,
			        .materialAssetIndex = materialAssetIndex,
			        .groupIndex = groupIndex,
			        .skeletonRefIndex = skeletonRefIndex,
			        .sourceNodeIndex = importedInstance.sourceNodeIndex,
			        .worldTransform = importedInstance.worldTransform});
		}

		for (const auto& importedGroup : importedScene.meshInstanceGroups)
		{
			const auto instanceCount = build.manifest.instances.size();
			const bool bRangeStartsInBounds = importedGroup.HasInstanceRange() && importedGroup.firstInstanceIndex < instanceCount;
			if (!bRangeStartsInBounds || importedGroup.instanceCount > instanceCount - importedGroup.firstInstanceIndex)
			{
				throw Diagnostics::Error("Imported mesh instance group references an instance range outside the cooked instance set.");
			}

			const Assets::CookedSceneInstanceRecord& firstInstance = build.manifest.instances[importedGroup.firstInstanceIndex];
			build.manifest.instanceGroups.push_back(
			    Assets::CookedSceneInstanceGroupRecord{
			        .meshAssetIndex = firstInstance.meshAssetIndex,
			        .materialAssetIndex = firstInstance.materialAssetIndex,
			        .firstInstance = importedGroup.firstInstanceIndex,
			        .instanceCount = importedGroup.instanceCount,
			        .groupKind = ToCookedInstanceGroupKind(importedGroup.groupKind),
			        .flags = importedGroup.flags});
		}
	}
}
