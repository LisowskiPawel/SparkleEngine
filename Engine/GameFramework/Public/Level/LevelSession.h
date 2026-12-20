#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
#include "Core/Public/Events/Event.h"

#include <memory>
#include <string>
#include <string_view>
#include <stop_token>
#include <vector>

struct LevelAsset;
class LevelRegistry;
class LevelSaveOperation;
class GameWorld;

namespace Assets
{
	class SceneLoadRun;
}

namespace enki
{
	class TaskScheduler;
}

class SPARKLE_ENGINE_API LevelSession final
{
public:
	LevelSession(GameWorld& world, enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::stop_token parentStop);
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
	void StartLevelChange(LevelAsset& requestedLevel) noexcept;
	void CompleteLevelChange() noexcept;
	bool CompleteLevelSave() noexcept;
	void RejectLevelLoad(std::string diagnostic) noexcept;

	GameWorld& m_gameWorld;
	std::unique_ptr<LevelRegistry> m_levelRegistry;
	std::unique_ptr<Assets::SceneLoadRun> m_load;
	std::unique_ptr<LevelSaveOperation> m_save;
	enki::TaskScheduler* m_io;
	enki::TaskScheduler* m_cpu;
	std::stop_token m_stop;
	Event<void(std::string_view), 16> m_levelChanged;
	LevelAsset* m_level = nullptr;
	LevelAsset* m_pendingLevelChange = nullptr;
	std::string m_lastLoadDiagnostic;
};
