#pragma once

#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"
#include "World/Extraction/WorldExtractionStorage.h"
#include "World/ECS/Components/AnimationComponents.h"
#include "World/ECS/ComponentStorage.h"

#include <span>
#include <vector>

class SkeletonResourceStore;
class WorldReadView;

namespace ECS
{
	class AnimationEvaluationStorage;
	class RenderObjectDeltaExtractor;
	class RenderObjectIdentityMap;

	class RenderSceneDynamicDataExtractor final
	{
	public:
		void BeginScene() noexcept;
		void ExtractObjects(std::span<const WorldExtractionStorage::MeshSlot> meshes, const RenderObjectDeltaExtractor& objects, RenderSceneDynamicData& dynamic);
		static void ExtractSkinning(
		    const ComponentStorage<SkinningState>& skinningStates,
		    const ComponentStorage<AnimationState>& animationStates,
		    const AnimationEvaluationStorage& animation,
		    const SkeletonResourceStore& skeletons,
		    std::span<const WorldExtractionStorage::MeshSlot> meshes,
		    const RenderObjectDeltaExtractor& objects,
		    RenderSceneDynamicData& dynamic);

		static void ExtractLights(const WorldReadView& readView, RenderObjectIdentityMap& identities, RenderSceneDynamicData& dynamic);

	private:
		static bool HasSameObjectData(const RenderObjectDynamicData& left, const RenderObjectDynamicData& right) noexcept;

		std::vector<RenderObjectDynamicData> m_publishedObjects;
		std::vector<RenderObjectDynamicData> m_currentObjects;
	};
}
