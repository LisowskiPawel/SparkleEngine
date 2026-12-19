#pragma once

#include "Animation/AnimationEvaluationStorage.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Transform.h"
#include "GameFramework/Public/World/SkyEnvironment.h"
#include "GameFramework/Public/World/WorldReadView.h"
#include "World/ECS/EntityRegistry.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"
#include "World/SceneMeshInstanceData.h"
#include "World/Resources/LevelResources.h"
#include "World/Systems/CameraSimulationInput.h"

#include <cstdint>
#include <span>
#include <vector>
#include <atomic>
#include <memory>
#include <optional>

class GameWorld;
class LevelInstallation;
struct enkiTaskScheduler;

namespace ECS
{
	class RenderFrameSubmissionExtractor;

	class GameWorldState final
	{
	public:
		GameWorldState();
		~GameWorldState() noexcept;

		bool IsAlive(EntityId entity) const noexcept { return m_registry.IsAlive(entity); }

		const MeshSourceIdentity& GetMeshSourceIdentity(EntityId entity) const noexcept;

		void AddCamera(SceneCameraEntry&& entry, bool bActive);
		bool IsCamera(EntityId entity) const noexcept;
		bool SetActiveCamera(EntityId entity) noexcept;

		void WriteCameraDesc(EntityId entity, const CameraDesc& desc) noexcept;
		void WriteTransform(EntityId entity, const Transform& transform) noexcept;
		Transform ReadTransform(EntityId entity) const noexcept;
		void WriteVisibility(EntityId entity, bool bVisible) noexcept;
		bool ReadVisibility(EntityId entity) const noexcept;

		EntityId AddMesh(const SceneMeshInstanceData& instance);
		std::span<const EntityId> GetMeshEntities() const noexcept;
		void WriteMeshMaterial(EntityId entity, MaterialHandle material) noexcept;
		void SetMeshInstanceGroups(std::vector<SceneMeshInstanceGroupData> groups);

		void AddLight(SceneLightDesc&& desc);

		bool IsLight(EntityId entity) const noexcept { return m_registry.Get<Light>(entity) != nullptr; }

		void WriteLight(EntityId entity, SceneLightDesc&& desc);

		bool ExecuteSystems(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, const CameraSimulationInput& input);

		void WriteSkyEnvironment(std::optional<SkyEnvironment> environment) noexcept;

		void CommitDerivedStateAndPublish();
		WorldReadView AcquireReadView(std::uint64_t generation) const noexcept;
		static WorldReadView AcquireEmptyReadView(std::uint64_t generation) noexcept;

	private:
		static constexpr std::size_t MaximumPendingChanges = 4096;

		friend class RenderFrameSubmissionExtractor;
		friend class ::GameWorld;
		friend class ::LevelInstallation;

		void MarkTransformDirty(EntityId entity) noexcept;
		void RecordChange(EntityId entity) noexcept;
		std::span<const EntityId> PrepareDirtyTransforms();
		bool RunFrameRanges(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, float deltaSeconds, std::span<const EntityId> dirtyTransforms);
		void EvaluateTransforms(std::span<const EntityId> entities) noexcept;
		void ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept;
		void PublishPendingChanges();
		void PublishReadView(std::span<const EntityId> changes);
		WorldCameraReadData BuildCameraReadData(EntityId entity) const;
		WorldLightReadData BuildLightReadData(EntityId entity) const;
		WorldMeshReadData BuildMeshReadData(EntityId entity) const;

		LevelResources m_resources;
		EntityRegistry m_registry;
		std::unique_ptr<LevelInstallation> m_installation;
		AnimationEvaluationStorage m_animationEvaluation;
		std::vector<RenderObjectDynamicData> m_meshFrame;
		std::vector<SceneMeshInstanceGroupData> m_meshInstanceGroups;
		std::optional<SkyEnvironment> m_skyEnvironment;
		std::vector<EntityId> m_dirtyTransforms;
		std::vector<EntityId> m_pendingChanges;
		std::atomic<std::shared_ptr<const WorldReadView::Storage>> m_publishedReadView;
		bool m_bRebuildCameraRows = false;
		bool m_bRebuildLightRows = false;
		bool m_bRebuildMeshRows = false;
		bool m_bSkyChanged = false;
		bool m_bEvaluateAllTransforms = true;
		EntityId m_activeCamera;
	};
}
