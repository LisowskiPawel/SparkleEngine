#pragma once

#include "Animation/AnimationEvaluationStorage.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigationSettings.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldReadView.h"
#include "World/Publication/WorldReadViewStorage.h"
#include "World/ECS/Components/MeshInstance.h"

#include <stop_token>

struct LevelDesc;
struct Mesh;
struct SceneCameraEntry;

namespace Assets
{
	class CookedAssetAllocationBudget;
	struct SceneLoadPackage;
}

namespace enki
{
	class TaskScheduler;
}

namespace ECS
{
	class RenderFrameSubmissionExtractor;

	class GameWorldState final
	{
	public:
		GameWorldState(
		    const LevelDesc& level,
		    Assets::CookedSceneManifest&& manifest,
		    Assets::SceneLoadPackage&& package,
		    Assets::CookedAssetAllocationBudget& budget,
		    std::uint32_t sceneIdentity,
		    std::stop_token stop);

		LevelDesc CaptureLevelSave(const LevelDesc& document) const;
		bool ApplyEdit(WorldEditPayload payload);
		bool ExecuteSystems(enki::TaskScheduler* scheduler, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
		WorldReadView AcquireReadView(std::uint64_t generation);
		static WorldReadView AcquireEmptyReadView(std::uint64_t generation) noexcept;

	private:
		friend class RenderFrameSubmissionExtractor;

		struct MeshFrame final
		{
			RenderObjectDynamicData Object;
			MaterialHandle PublishedMaterial;
			bool bTransformDirty = true;
			bool bPendingUpdate = true;
		};

		struct VariantMesh final
		{
			std::uint32_t Slot;
			MaterialHandle BaseMaterial;
		};

		WorldReadView::Storage& EditScene();
		EntityId CreateEntity();
		void AddCamera(SceneCameraEntry&& entry, bool bActive);
		void AddLight(SceneLightDesc&& desc);
		void AddMeshes(const LevelDesc& level, const Assets::CookedSceneManifest& manifest, std::stop_token stop);
		void AddMesh(WorldMeshReadData mesh, MeshInstance binding, std::uint32_t fallback, bool bHasVariants);

		bool ApplyCommand(SetActiveCameraCommand command);
		bool ApplyCommand(const SetCameraDescriptionCommand& command);
		bool ApplyCommand(SetLightDescriptionCommand&& command);
		bool ApplyCommand(const SetLocalTransformCommand& command);
		bool ApplyCommand(SetEntityVisibilityCommand command);
		bool ApplyCommand(SetSkyEnvironmentCommand&& command);
		bool ApplyCommand(SetMaterialVariantCommand command);
		void UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
		bool RunFrameRanges(enki::TaskScheduler* scheduler, float elapsed);
		void ExtractMeshRange(std::uint32_t begin, std::uint32_t end) noexcept;

		std::vector<std::shared_ptr<const Mesh>> m_meshResources;
		std::vector<Assets::CookedAssetId> m_materialSources;
		RenderMaterialTable m_materials;
		std::vector<Assets::CookedSceneMaterialVariantMappingRecord> m_variantMappings;
		std::vector<VariantMesh> m_variantMeshes;
		AnimationEvaluationStorage m_animationEvaluation;
		std::vector<MeshInstance> m_meshBindings;
		std::vector<MeshFrame> m_meshFrame;
		std::vector<SceneMeshInstanceGroupKind> m_meshInstanceGroups;
		std::shared_ptr<WorldReadView::Storage> m_scene = std::make_shared<WorldReadView::Storage>();
		EntityId::Slot m_nextEntitySlot = 0;
	};
}
