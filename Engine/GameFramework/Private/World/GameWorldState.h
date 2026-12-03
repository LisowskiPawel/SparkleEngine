#pragma once

#include "Animation/AnimationEvaluationStorage.h"
#include "Animation/AnimationClipResource.h"
#include "GameFramework/Public/Scene/Camera/CameraDesc.h"
#include "GameFramework/Public/Scene/Camera/SceneCameraEntry.h"
#include "GameFramework/Public/Scene/Lighting/SceneLightDesc.h"
#include "GameFramework/Public/Scene/Transform.h"
#include "GameFramework/Public/World/SkyEnvironment.h"
#include "GameFramework/Public/World/WorldReadView.h"
#include "World/ECS/EntityRegistry.h"
#include "World/Extraction/WorldExtractionStorage.h"
#include "World/SceneMeshInstanceData.h"
#include "World/Systems/GameWorldSystems.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <atomic>
#include <memory>
#include <optional>

class SkeletonResourceStore;
class GameWorld;
class LevelInstallation;
struct LevelResources;

namespace ECS
{
	class RenderFrameSubmissionExtractor;
	class GameWorldSystemExecution;
	struct GameWorldSystemExecutionContext;

	class GameWorldState final
	{
	public:
		GameWorldState();
		~GameWorldState() noexcept;

		bool IsAlive(EntityId entity) const noexcept { return m_registry.IsAlive(entity); }

		const MeshSourceIdentity& GetMeshSourceIdentity(EntityId entity) const noexcept;

		EntityId AddCamera(SceneCameraEntry&& entry, bool bActive = false);
		std::span<const EntityId> GetCameraEntities() const noexcept;
		bool IsCamera(EntityId entity) const noexcept;
		std::optional<SceneCameraEntry> ReadCamera(EntityId entity) const;
		bool SetActiveCamera(EntityId entity) noexcept;

		EntityId GetActiveCamera() const noexcept { return m_activeCamera; }

		bool WriteCameraDesc(EntityId entity, const CameraDesc& desc) noexcept;
		bool WriteTransform(EntityId entity, const Transform& transform) noexcept;
		Transform ReadTransform(EntityId entity) const noexcept;
		bool WriteVisibility(EntityId entity, bool bVisible) noexcept;
		bool ReadVisibility(EntityId entity) const noexcept;

		EntityId AddMesh(const SceneMeshInstanceData& instance);
		std::span<const EntityId> GetMeshEntities() const noexcept;
		bool WriteMeshMaterial(EntityId entity, MaterialHandle material) noexcept;
		void SetMeshInstanceGroups(std::vector<SceneMeshInstanceGroupData> groups);

		std::span<const WorldExtractionStorage::MeshSlot> GetExtractedMeshes() const noexcept { return m_extraction.GetExtractedMeshes(); }

		std::span<const SceneMeshInstanceGroupData> GetExtractedMeshGroups() const noexcept { return m_extraction.GetMeshGroups(); }

		EntityId AddLight(SceneLightDesc&& desc);
		std::optional<SceneLightDesc> ReadLight(EntityId entity) const;
		bool WriteLight(EntityId entity, SceneLightDesc&& desc);

		EntityId AddAnimationClip(AnimationClipResource&& clip, AnimationClipResourceStore& resources);
		bool ExecuteSystems(const GameWorldSystemExecutionContext& context);

		std::optional<SkyEnvironment> ReadSkyEnvironment() const { return m_skyEnvironment; }

		void WriteSkyEnvironment(SkyEnvironment environment) noexcept;
		void RemoveSkyEnvironment() noexcept;
		void NotifyResourceChanged() noexcept;

		void CommitDerivedStateAndPublish();
		WorldReadView AcquireReadView(std::uint64_t generation) const noexcept;
		static WorldReadView AcquireEmptyReadView(std::uint64_t generation) noexcept;

	private:
		static constexpr std::size_t MaximumPendingChanges = 4096;

		friend class RenderFrameSubmissionExtractor;
		friend class GameWorldSystemExecution;
		friend class ::GameWorld;

		void MarkTransformDirty(EntityId entity) noexcept;
		bool AddMeshComponents(EntityId entity, const SceneMeshInstanceData& instance);
		bool AddMeshSkinning(EntityId entity, const SceneMeshInstanceData& instance);
		void PrepareTransformWork();
		void CommitExtraction();
		void RecordChange(EntityId entity) noexcept;
		std::span<const EntityId> PrepareDirtyTransforms();
		void CommitDirtyTransforms(std::span<const EntityId> entities);
		void PublishPendingChanges();
		void PublishReadView(std::span<const EntityId> changes);
		WorldCameraReadData BuildCameraReadData(EntityId entity) const;
		WorldLightReadData BuildLightReadData(EntityId entity) const;
		WorldMeshReadData BuildMeshReadData(EntityId entity) const;

		EntityRegistry m_registry;
		std::unique_ptr<LevelInstallation> m_installation;
		AnimationEvaluationStorage m_animationEvaluation;
		WorldExtractionStorage m_extraction;
		std::vector<EntityId> m_transformWork;
		std::vector<SceneMeshInstanceGroupData> m_meshInstanceGroups;
		std::optional<SkyEnvironment> m_skyEnvironment;
		std::vector<EntityId> m_dirtyTransforms;
		std::vector<EntityId> m_pendingChanges;
		std::atomic<std::shared_ptr<const WorldReadView::Storage>> m_publishedReadView;
		bool m_bRebuildCameraRows = false;
		bool m_bRebuildLightRows = false;
		bool m_bRebuildMeshRows = false;
		bool m_bForceFullPublication = true;
		bool m_bEvaluateAllTransforms = false;
		EntityId m_activeCamera;
	};
}
