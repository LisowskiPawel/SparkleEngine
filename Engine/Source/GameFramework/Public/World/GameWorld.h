// The simulated world: owns the loaded level's entities, updates them each frame and extracts what the renderer draws.

#pragma once

#include "GameFramework/Public/Camera/CameraNavigation.h"
#include "GameFramework/Public/GameFrameworkAPI.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <cstdint>
#include <memory>

class CameraInput;
class GameWorldState;
class InputSystem;
class TaskLanes;
struct LevelDesc;

class SPARKLE_GAMEFRAMEWORK_API GameWorld final
{
public:
	explicit GameWorld(const TaskLanes& tasks);
	~GameWorld() noexcept;

	GameWorld(const GameWorld&) = delete;
	GameWorld& operator=(const GameWorld&) = delete;

	// Lets keyboard and mouse fly the active camera; without it cameras move only through edits. The input system outlives the world.
	void BindCameraInput(InputSystem& inputSystem);

	void Update(float deltaSeconds);
	RenderFrameSubmission ExtractRenderFrameSubmission(std::uint64_t frameId);

	// Acquire on the game thread. The returned view owns its immutable rows.
	WorldReadView AcquireReadView() const;

	// Changes whenever a level is installed or retired, so holders of entity ids can tell that theirs are stale.
	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	// Called on the game thread. An edit made against an older generation is refused.
	WorldEditResult SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration);

private:
	// The level session decides which level the world holds.
	friend class LevelSession;
	void RetireLevel() noexcept;
	std::uint32_t GetNextLevelIdentity() const;
	void InstallLevel(std::unique_ptr<GameWorldState> state);
	LevelDesc CaptureLevelSave(const LevelDesc& document) const;

	std::unique_ptr<GameWorldState> m_state;
	const TaskLanes& m_tasks;
	std::unique_ptr<CameraInput> m_cameraInput;
	CameraNavigationSettings m_cameraNavigationSettings;
	std::uint64_t m_generation = 1;
	std::uint64_t m_renderedGeneration = 0;
};
