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
	if (!m_level.sceneAsset.empty() && !m_cancel.stop_requested())
	{
		files.emplace(Filesystem::GetCookedAssetRootPath(), m_cancel.get_token());
		scene.description = LoadSceneDescription(*files, m_level.sceneAsset);
		LoadSceneResources(m_ioLane, *files, scene);
	}
	if (m_cancel.stop_requested())
	{
		return;
	}

	LevelParsing::ValidateSkyTexture(m_level.sky);
	m_world = std::make_unique<GameWorldState>(m_level, std::move(scene), m_sceneIdentity, m_cancel.get_token());
}

std::unique_ptr<GameWorldState> SceneLoadRun::TakeWorld()
{
	if (m_failure)
	{
		std::rethrow_exception(m_failure);
	}
	if (!m_world)
	{
		throw Diagnostics::Error("Scene load cancelled before the world was built.");
	}
	return std::move(m_world);
}
