#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigationSettings.h"
#include "GameFramework/Public/World/WorldReadView.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/World/WorldEditCommand.h"

#include <cstdint>
#include <memory>

namespace ECS
{
	class GameWorldState;
	class RenderFrameSubmissionExtractor;
}

namespace Assets
{
	struct SceneLoadPackage;
}

struct LevelDesc;

namespace enki
{
	class TaskScheduler;
}

class SPARKLE_ENGINE_API GameWorld final
{
public:
	explicit GameWorld(enki::TaskScheduler* frameScheduler);
	~GameWorld() noexcept;

	GameWorld(const GameWorld&) = delete;
	GameWorld& operator=(const GameWorld&) = delete;
	GameWorld(GameWorld&&) = delete;
	GameWorld& operator=(GameWorld&&) = delete;

	void Update(float deltaSeconds, const CameraInputIntent& cameraIntent = {});
	RenderFrameSubmission ExtractRenderFrameSubmission(std::uint64_t frameId);
	// Acquire on the game thread. The returned view owns its immutable rows.
	WorldReadView AcquireReadView() const;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	// Called by the game-thread Editor. Read snapshots publish at update or save.
	WorldEditResult SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration);

private:
	friend class LevelSession;
	LevelDesc CaptureLevelSave(const LevelDesc& document);
	void RetireLevel() noexcept;
	void BeginLevelInstallation(Assets::SceneLoadPackage&& package);
	bool AdvanceLevelInstallation();
	bool IsInstallingLevel() const noexcept;
	bool HasPublishedLevel() const noexcept;

	std::unique_ptr<ECS::GameWorldState> m_state;
	enki::TaskScheduler* m_frameScheduler = nullptr;
	CameraNavigationSettings m_cameraNavigationSettings;
	std::uint64_t m_generation = 1;
	std::unique_ptr<ECS::RenderFrameSubmissionExtractor> m_renderFrameSubmissionExtractor;
};
