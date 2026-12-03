#include "PCH.h"
#include "Level/Loading/SceneLoadExecutor.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Level/Loading/SceneLoadRun.h"
#include "Level/Loading/SceneLoadWorkState.h"
#include <utility>

namespace Assets
{
	SceneLoadExecutor::SceneLoadExecutor(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop) :
	    m_io(io),
	    m_cpu(cpu),
	    m_parentStop(parentStop)
	{
	}

	SceneLoadExecutor::~SceneLoadExecutor()
	{
		if (m_current)
		{
			m_current->Cancel();
			m_current->Join();
		}
	}

	void SceneLoadExecutor::Start(LevelDesc level)
	{
		if (m_current)
		{
			throw Diagnostics::Error("A scene load was started before the previous request settled and was consumed.");
		}
		auto work = std::make_unique<SceneLoadWorkState>(Filesystem::GetCookedAssetRootPath());
		work->PreparePackage(std::move(level));
		auto run = std::make_unique<SceneLoadRun>(m_io, m_cpu, m_parentStop, std::move(work));
		run->Prepare();
		m_current = std::move(run);
		m_current->Submit();
	}

	void SceneLoadExecutor::Cancel() noexcept
	{
		if (m_current)
		{
			m_current->Cancel();
		}
	}

	std::optional<SceneLoadCompletion> SceneLoadExecutor::ConsumeSettled()
	{
		if (!m_current || !m_current->IsSettled())
		{
			return std::nullopt;
		}
		auto settled = std::move(m_current);
		return settled->TakeCompletion();
	}

}
