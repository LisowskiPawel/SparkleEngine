#pragma once

#include "Animation/AnimationEvaluationStorage.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigationSettings.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldReadView.h"
#include "World/ECS/ComponentStorage.h"
#include "World/Resources/LevelResources.h"
#include "World/SceneMeshInstanceData.h"

#include <atomic>

class GameWorld;
class LevelInstallation;
struct SceneCameraEntry;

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
		GameWorldState();
		~GameWorldState() noexcept;

		std::span<const MeshInstance> GetMeshBindings() const noexcept { return m_meshBindings; }

		bool ApplyEdit(WorldEditPayload payload);
		bool ExecuteSystems(enki::TaskScheduler* scheduler, std::uint32_t sceneIdentity, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
		void PublishReadView();
		WorldReadView AcquireReadView(std::uint64_t generation) const noexcept;
		static WorldReadView AcquireEmptyReadView(std::uint64_t generation) noexcept;

	private:
		friend class RenderFrameSubmissionExtractor;
		friend class ::GameWorld;
		friend class ::LevelInstallation;

		struct MeshFrame final
		{
			RenderObjectDynamicData Object;
			MaterialHandle PublishedMaterial;
			bool bTransformDirty = true;
			bool bPendingUpdate = true;
		};

		struct MaterialVariantBinding final
		{
			MaterialVariantIndex Variant;
			EntityId Entity;
			MaterialHandle Material;
			MaterialHandle BaseMaterial;
		};

		EntityId CreateEntity();
		void AddCamera(SceneCameraEntry&& entry, bool bActive);
		void AddLight(SceneLightDesc&& desc);
		EntityId AddMesh(SceneMeshInstanceData instance);
		void WriteSkyEnvironment(std::optional<SkyEnvironment> environment) noexcept;

		bool ApplyCommand(SetActiveCameraCommand command);
		bool ApplyCommand(const SetCameraDescriptionCommand& command);
		bool ApplyCommand(SetLightDescriptionCommand&& command);
		bool ApplyCommand(const SetLocalTransformCommand& command);
		bool ApplyCommand(SetEntityVisibilityCommand command);
		bool ApplyCommand(SetSkyEnvironmentCommand&& command);
		bool ApplyCommand(SetMaterialVariantCommand command);
		void UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
		bool RunFrameRanges(enki::TaskScheduler* scheduler, std::uint32_t sceneIdentity, float elapsed);
		void ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept;

		LevelResources m_resources;
		ComponentStorage<WorldCameraReadData> m_cameras;
		ComponentStorage<WorldLightReadData> m_lights;
		ComponentStorage<WorldMeshReadData> m_meshes;
		std::shared_ptr<const std::vector<std::string>> m_materialVariantNames;
		MaterialVariantIndex m_activeMaterialVariant = kInvalidMaterialVariantIndex;
		std::vector<MaterialVariantBinding> m_variantBindings;
		std::unique_ptr<LevelInstallation> m_installation;
		AnimationEvaluationStorage m_animationEvaluation;
		std::vector<MeshInstance> m_meshBindings;
		std::vector<MeshFrame> m_meshFrame;
		std::vector<SceneMeshInstanceGroupKind> m_meshInstanceGroups;
		std::optional<SkyEnvironment> m_skyEnvironment;
		std::atomic<std::shared_ptr<const WorldReadView::Storage>> m_publishedReadView;
		EntityId::Slot m_nextEntitySlot = 0;
		EntityId m_activeCamera;
		bool m_bSkyChanged = false;
	};
}
