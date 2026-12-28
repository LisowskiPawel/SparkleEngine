// Owns the entities, resources and per-frame state of one installed level.

#pragma once

#include "Animation/AnimationPlayback.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "GameFramework/Public/Camera/CameraNavigation.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "World/WorldReadViewStorage.h"

#include <TaskScheduler.h>

#include <stop_token>

struct LevelDesc;
struct LoadedScene;

// Where one mesh of the level comes from in its scene asset.
struct MeshInstance final
{
	std::uint64_t SourceInstanceId = 0;
	std::uint32_t SourceNodeIndex = EntityId::InvalidSlot;
	std::uint32_t SourceRecord = 0;
	Assets::AssetId SkeletonAssetId = Assets::InvalidAssetId;
	std::uint32_t MeshResourceIndex = 0;
};

class GameWorldState final
{
public:
	// Built on a load worker. A stop request abandons construction by throwing.
	GameWorldState(const LevelDesc& level, LoadedScene&& loaded, std::uint32_t sceneIdentity, std::stop_token stop);

	LevelDesc CaptureLevelSave(const LevelDesc& document) const;
	bool ApplyEdit(WorldEditPayload payload);

	// A null frame lane evaluates animation on the calling thread. Returns false when an animation could not be evaluated.
	bool Update(enki::TaskScheduler* frameLane, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
	WorldReadView AcquireReadView(std::uint64_t generation) const;

	// A scene reset hands the level's materials and joint ranges to the submission; it happens once per level.
	void ExtractRenderFrame(RenderFrameSubmission& submission);

private:
	static void NormalizeLightTransform(SceneLightDesc& light) noexcept;

	WorldReadView::Storage& EditScene();
	EntityId CreateEntity();

	void AddCamera(const CameraDesc& camera);
	void AddCameras(const LevelDesc& level, const SceneDesc& scene);
	void AddLight(SceneLightDesc light);
	void AddMeshes(const LevelDesc& level, const SceneDesc& scene, std::stop_token stop);
	void AddMesh(WorldMeshReadData mesh, MeshInstance binding, std::uint32_t fallbackMaterial);

	bool ApplyCommand(SetActiveCameraCommand command);
	bool ApplyCommand(const SetCameraDescriptionCommand& command);
	bool ApplyCommand(AddLightCommand&& command);
	bool ApplyCommand(SetLightDescriptionCommand&& command);
	bool ApplyCommand(const SetLocalTransformCommand& command);
	bool ApplyCommand(SetEntityVisibilityCommand command);
	bool ApplyCommand(SetSkyEnvironmentCommand&& command);

	void UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds);
	bool EvaluateAnimation(enki::TaskScheduler* frameLane, float deltaSeconds);

	void ExtractMeshes(RenderSceneUpdate& scene);
	void ExtractLights(std::uint32_t sceneIdentity, RenderSceneDynamicData& dynamic) const;

	std::vector<std::shared_ptr<const Mesh>> m_meshResources;
	std::vector<Assets::AssetId> m_materialSources;
	RenderMaterialTable m_materials;
	AnimationPlayback m_animation;

	// Mesh rows and their bindings share one dense order, and so do the meshes the renderer has yet to hear changed.
	std::vector<MeshInstance> m_meshBindings;
	std::vector<bool> m_meshChanged;
	std::shared_ptr<WorldReadView::Storage> m_scene = std::make_shared<WorldReadView::Storage>();
	EntityId::Slot m_nextEntitySlot = 0;
	bool m_bSkyDirty = false;
};
