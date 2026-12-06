#include "PCH.h"

#include "Level/Loading/SceneLoadRun.h"

#include "Core/Public/Diagnostics/Error.h"

#include <TaskScheduler_c.h>
#include <new>

namespace Assets
{
	SceneLoadRun::~SceneLoadRun() noexcept
	{
		if (m_bStarted && !IsSettled())
		{
			Cancel();
			Join();
		}
		for (auto& range : m_ranges)
		{
			if (range.ReadTask)
			{
				enkiDeletePinnedTask(m_io, range.ReadTask);
			}
			if (range.DecodeTask)
			{
				enkiDeletePinnedTask(m_cpu, range.DecodeTask);
			}
		}
	}

	void SceneLoadRun::PrepareRangeTasks()
	{
		if (!m_io && !m_cpu)
		{
			return;
		}
		if (!m_io || !m_cpu)
		{
			throw Diagnostics::Error("Scene loading requires both native I/O and CPU resources, or neither.");
		}
		const auto ioConfig = enkiGetTaskSchedulerConfig(m_io);
		const auto cpuConfig = enkiGetTaskSchedulerConfig(m_cpu);
		if (!ioConfig.numTaskThreadsToCreate || !cpuConfig.numTaskThreadsToCreate)
		{
			throw Diagnostics::Error("Scene loading requires physical native I/O and CPU workers.");
		}

		const auto rangeCount = m_sceneAsset.empty() ? 1u : static_cast<unsigned int>(m_ranges.size());
		for (unsigned int index = 0; index < rangeCount; ++index)
		{
			auto& range = m_ranges[index];
			const auto cpuWorker = cpuConfig.numExternalTaskThreads + 1 + index % cpuConfig.numTaskThreadsToCreate;
			range.DecodeTask = enkiCreatePinnedTask(
			    m_cpu,
			    [](void* argument) noexcept
			    {
				    auto& work = *static_cast<ResourceRange*>(argument);
				    work.Owner.Decode(work);
			    },
			    cpuWorker);
			if (!range.DecodeTask)
			{
				throw std::bad_alloc();
			}
			enkiSetArgsPinnedTask(range.DecodeTask, &range);

			if (!m_sceneAsset.empty())
			{
				const auto ioWorker = ioConfig.numExternalTaskThreads + 1 + index % ioConfig.numTaskThreadsToCreate;
				range.ReadTask = enkiCreatePinnedTask(
				    m_io,
				    [](void* argument) noexcept
				    {
					    auto& work = *static_cast<ResourceRange*>(argument);
					    work.Owner.Read(work);
				    },
				    ioWorker);
				if (!range.ReadTask)
				{
					throw std::bad_alloc();
				}
				enkiSetArgsPinnedTask(range.ReadTask, &range);
			}
		}
	}

	void SceneLoadRun::SubmitRemainingRead() noexcept
	{
		m_remainingDecodes.store(static_cast<unsigned int>(m_ranges.size()), std::memory_order_relaxed);
		SubmitRead(m_ranges.back());
	}

	void SceneLoadRun::SubmitRead(ResourceRange& range) noexcept
	{
		if (m_io)
		{
			enkiAddPinnedTask(m_io, range.ReadTask);
		}
		else
		{
			Read(range);
		}
	}

	void SceneLoadRun::SubmitDecode(ResourceRange& range) noexcept
	{
		if (m_cpu)
		{
			enkiAddPinnedTask(m_cpu, range.DecodeTask);
		}
		else
		{
			Decode(range);
		}
	}

	void SceneLoadRun::FinishDecode(ResourceRange& range) noexcept
	{
		range.Files.Reset();
		// The last decode sees all range outputs and failures. The owner still joins the native tasks.
		if (m_remainingDecodes.fetch_sub(1, std::memory_order_acq_rel) == 1 && !IsCancelled() && !FirstFailure())
		{
			try
			{
				PrepareInstallation();
			}
			catch (...)
			{
				range.Failure = std::current_exception();
			}
		}
	}

	bool SceneLoadRun::IsSettled() const noexcept
	{
		if (!m_bStarted)
		{
			return false;
		}
		// Read zero admits read one. Each read admits its decode before the native read completes.
		for (const auto& range : m_ranges)
		{
			const bool bReadSettled = !range.ReadTask || enkiIsPinnedTaskComplete(m_io, range.ReadTask);
			if (!bReadSettled)
			{
				return false;
			}
			const bool bDecodeSettled = !range.DecodeTask || enkiIsPinnedTaskComplete(m_cpu, range.DecodeTask);
			if (!bDecodeSettled)
			{
				return false;
			}
		}
		return true;
	}

	void SceneLoadRun::Join() noexcept
	{
		for (const auto& range : m_ranges)
		{
			if (range.ReadTask)
			{
				enkiWaitForPinnedTask(m_io, range.ReadTask);
			}
			if (range.DecodeTask)
			{
				enkiWaitForPinnedTask(m_cpu, range.DecodeTask);
			}
		}
	}
}
