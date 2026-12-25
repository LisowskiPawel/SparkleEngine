// Owns which level is active and runs level changes and saves to completion.

#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
#include "Core/Public/Events/Event.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct LevelDesc;
class GameWorld;
class LevelRegistry;
class LevelSaveOperation;
class SceneLoadRun;
class TaskLanes;

class SPARKLE_GAMEFRAMEWORK_API LevelSession final
{
public:
	LevelSession(GameWorld& world, const TaskLanes& tasks);
	~LevelSession() noexcept;

	LevelSession(const LevelSession&) = delete;
	LevelSession& operator=(const LevelSession&) = delete;
	LevelSession(LevelSession&&) = delete;
	LevelSession& operator=(LevelSession&&) = delete;

	bool HasActiveLevel() const noexcept;

	bool IsLevelChangeInProgress() const noexcept;

	std::vector<std::string> GetRegisteredLevelNames() const;

	Event<void(std::string_view), 16>& OnLevelChanged() noexcept { return m_levelChanged; }

	std::string_view GetLastLoadDiagnostic() const noexcept { return m_lastLoadDiagnostic; }

	void RequestLevelChange(std::string_view requestedLevelName) noexcept;
	void ProcessPendingLevelChange() noexcept;
	void RequestLevelReload() noexcept;

	std::string_view GetActiveLevelName() const noexcept;

	bool CanSaveActiveLevel() const;
	bool SaveActiveLevel() noexcept;

private:
	void CompleteLevelChange();
	bool CompleteLevelSave() noexcept;
	void RejectLevelLoad(std::string diagnostic) noexcept;

	GameWorld& m_gameWorld;
	std::unique_ptr<LevelRegistry> m_levelRegistry;
	std::unique_ptr<SceneLoadRun> m_load;
	std::unique_ptr<LevelSaveOperation> m_save;
	const TaskLanes& m_tasks;
	Event<void(std::string_view), 16> m_levelChanged;
	LevelDesc* m_level = nullptr;
	LevelDesc* m_pendingLevelChange = nullptr;
	std::string m_lastLoadDiagnostic;
};
