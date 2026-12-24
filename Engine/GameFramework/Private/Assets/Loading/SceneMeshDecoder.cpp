#include "Assets/Loading/SceneMeshDecoder.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/MeshAssetLoader.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

namespace Assets
{
	void DecodeMeshResources(
	    std::span<const CookedSceneMeshAssetRef> references,
	    const Files::FileSetReadScope& files,
	    CookedAssetAllocationBudget& budget,
	    std::span<std::shared_ptr<const Mesh>> resources)
	{
		for (std::size_t index = 0; index < references.size(); ++index)
		{
			const auto& reference = references[index];
			const auto path = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId);
			const auto mapped = files.Map(path);
			resources[index] = MeshAssetLoader::Decode(mapped.GetBytes(), reference.meshAssetId, reference.meshAssetKind, budget);
		}
	}

}
