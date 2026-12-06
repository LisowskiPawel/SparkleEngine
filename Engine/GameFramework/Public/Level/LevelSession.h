#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
#include "Core/Public/Events/Event.h"

#include <memory>
#include <string>
#include <string_view>
#include <stop_token>
#include <vector>

class LevelAsset;
class LevelRegistry;
class LevelSaveOperation;
class GameWorld;

namespace Assets
{
	class SceneLoadRun;
}
struct enkiTaskScheduler;

class SPARKLE_ENGINE_API LevelSession final
{
public:
	LevelSession(GameWorld& world, enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop);
	~LevelSession() noexcept;

	LevelSession(const LevelSession&) = delete;
	LevelSession& operator=(const LevelSession&) = delete;
	LevelSession(LevelSession&&) = delete;
	LevelSession& operator=(LevelSession&&) = delete;

	bool HasActiveLevel() const noexcept { return m_activeLevel != nullptr; }

	bool IsLevelChangeInProgress() const noexcept { return m_loadingLevel != nullptr; }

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
	void InitializeStartupLevel() noexcept;
	void StartLevelChange(LevelAsset& requestedLevel) noexcept;
	void CompleteLevelChange() noexcept;
	bool CompleteLevelSave() noexcept;
	void RejectLevelLoad(std::string diagnostic) noexcept;
	void PublishLoadedLevel();

	GameWorld& m_gameWorld;
	std::unique_ptr<LevelRegistry> m_levelRegistry;
	std::unique_ptr<Assets::SceneLoadRun> m_load;
	std::unique_ptr<LevelSaveOperation> m_save;
	enkiTaskScheduler* m_io;
	enkiTaskScheduler* m_cpu;
	std::stop_token m_stop;
	Event<void(std::string_view), 16> m_levelChanged;
	LevelAsset* m_activeLevel = nullptr;
	LevelAsset* m_pendingLevelChange = nullptr;
	LevelAsset* m_loadingLevel = nullptr;
	std::string m_lastLoadDiagnostic;
};
