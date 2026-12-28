// Owns which level is active and runs level changes and saves to completion.

#pragma once

#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Events/Event.h"
#include "GameFramework/Public/GameFrameworkAPI.h"

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class GameWorld;
class LevelSaveOperation;
class SceneLoadRun;
class TaskLanes;

class SPARKLE_GAMEFRAMEWORK_API LevelSession final
{
public:
	using LevelsByName = std::map<std::string, LevelDesc, std::less<>>;

	LevelSession(GameWorld& world, const TaskLanes& tasks);
	~LevelSession() noexcept;

	LevelSession(const LevelSession&) = delete;
	LevelSession& operator=(const LevelSession&) = delete;

	bool HasActiveLevel() const noexcept;

	bool IsLevelChangeInProgress() const noexcept;

	std::vector<std::string> GetRegisteredLevelNames() const;

	Event<void(std::string_view)>& OnLevelChanged() noexcept { return m_levelChanged; }

	std::string_view GetLastLoadDiagnostic() const noexcept { return m_lastLoadDiagnostic; }

	void DismissLastLoadDiagnostic() noexcept { m_lastLoadDiagnostic.clear(); }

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

	// Levels stay where they are for the session: the active and the pending level point into this map.
	LevelsByName m_levels;
	std::unique_ptr<SceneLoadRun> m_load;
	std::chrono::steady_clock::time_point m_loadStart;
	std::unique_ptr<LevelSaveOperation> m_save;
	const TaskLanes& m_tasks;
	Event<void(std::string_view)> m_levelChanged;
	LevelDesc* m_level = nullptr;
	LevelDesc* m_pendingLevelChange = nullptr;
	std::string m_lastLoadDiagnostic;
};
