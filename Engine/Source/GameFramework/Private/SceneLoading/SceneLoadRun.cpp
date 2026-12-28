// One asynchronous scene load, from stored assets to an installable world state.

#include "SceneLoading/SceneLoadRun.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "SceneLoading/LoadedScene.h"

#include <optional>
#include <utility>

SceneLoadRun::SceneLoadRun(enki::TaskScheduler* ioLane, const LevelDesc& level, std::uint32_t sceneIdentity) :
	m_ioLane(ioLane),
	m_level(level),
	m_sceneIdentity(sceneIdentity),
	m_task(ioLane, [this] { Load(); })
{
}

SceneLoadRun::~SceneLoadRun() noexcept
{
	Cancel();
}

void SceneLoadRun::Load() noexcept
{
	try
	{
		BuildWorld();
	}
	catch (...)
	{
		m_failure = std::current_exception();
	}
}

void SceneLoadRun::BuildWorld()
{
	LoadedScene scene;

	// The cooked files stay locked for reading until the world owns everything loaded from them.
	std::optional<Files::DirectoryReadLock> files;
	const bool bImportScene = !m_level.SceneAsset.empty() && !m_cancel.stop_requested();
	if (bImportScene)
	{
		const auto cookedAssetRootPath = Filesystem::GetCookedAssetRootPath();
		const auto stopToken = m_cancel.get_token();
		files.emplace(cookedAssetRootPath, stopToken);
		scene.Description = LoadSceneDescription(*files, m_level.SceneAsset);
		LoadSceneResources(m_ioLane, *files, scene);
	}

	const bool bStopRequested = m_cancel.stop_requested();
	if (bStopRequested)
	{
		return;
	}

	LevelParsing::ValidateSkyTexture(m_level.Sky);
	const auto stopToken = m_cancel.get_token();
	m_world = std::make_unique<GameWorldState>(m_level, std::move(scene), m_sceneIdentity, stopToken);
}

std::unique_ptr<GameWorldState> SceneLoadRun::TakeWorld()
{
	const bool bHasFailure = static_cast<bool>(m_failure);
	if (bHasFailure)
	{
		std::rethrow_exception(m_failure);
	}

	const bool bHasWorld = static_cast<bool>(m_world);
	if (!bHasWorld)
	{
		throw Diagnostics::Error("Scene load cancelled before the world was built.");
	}

	return std::move(m_world);
}
