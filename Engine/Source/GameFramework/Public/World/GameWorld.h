// The simulated world: owns the loaded level's entities, updates them each frame and extracts what the renderer draws.

#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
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

class CameraInput;
class InputSystem;
class TaskLanes;

class SPARKLE_GAMEFRAMEWORK_API GameWorld final
{
public:
	explicit GameWorld(const TaskLanes& tasks);
	~GameWorld() noexcept;

	GameWorld(const GameWorld&) = delete;
	GameWorld& operator=(const GameWorld&) = delete;
	GameWorld(GameWorld&&) = delete;
	GameWorld& operator=(GameWorld&&) = delete;

	// Lets keyboard and mouse fly the active camera; without it cameras move only through edits. The input system outlives the world.
	void BindCameraInput(InputSystem& inputSystem);

	void Update(float deltaSeconds);
	RenderFrameSubmission ExtractRenderFrameSubmission(std::uint64_t frameId);
	// Acquire on the game thread. The returned view owns its immutable rows.
	WorldReadView AcquireReadView() const;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	// Called by the game-thread Editor. Read snapshots publish at update or save.
	WorldEditResult SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration);

private:
	friend class LevelSession;
	void RetireLevel() noexcept;
	std::uint32_t GetNextLevelIdentity() const;
	void InstallLevel(std::unique_ptr<ECS::GameWorldState> state);

	std::unique_ptr<ECS::GameWorldState> m_state;
	const TaskLanes& m_tasks;
	std::unique_ptr<CameraInput> m_cameraInput;
	CameraNavigationSettings m_cameraNavigationSettings;
	std::uint64_t m_generation = 1;
	std::unique_ptr<ECS::RenderFrameSubmissionExtractor> m_renderFrameSubmissionExtractor;
};
