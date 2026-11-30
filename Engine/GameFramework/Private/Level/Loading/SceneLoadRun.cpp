#include "PCH.h"
#include "Level/Loading/SceneLoadRun.h"

#include "Level/Loading/SceneLoadCompletion.h"
#include "Level/Loading/SceneLoadWorkState.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include <TaskScheduler_c.h>
#include <algorithm>
#include <new>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_sceneLoadLogger, "GameFramework.SceneLoad");

namespace Assets
{
	SceneLoadRun::SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, std::unique_ptr<SceneLoadWorkState> work) :
	    m_io(io),
	    m_cpu(cpu),
	    m_parentStop(parentStop),
	    m_work(std::move(work)),
	    m_items(m_work->Package->Level.sceneAsset.empty() ? 0 : SceneLoadWorkState::ResourceBatchCount)
	{
		for (std::size_t index = 0; index < m_items.size(); ++index)
		{
			m_items[index].Owner = this;
			m_items[index].Index = index;
		}
	}

	SceneLoadRun::~SceneLoadRun() noexcept
	{
		if (m_bSubmitted && !IsSettled())
		{
			Diagnostics::Fatal(g_sceneLoadLogger, __FILE__, __LINE__, "Accepted scene work must be joined before destroying its native argument storage.");
		}
		ReleaseFinalizationGate();
		ReleaseResourceWork();
	}

	void SceneLoadRun::ReleaseFinalizationGate() noexcept
	{
		for (const auto& item : m_items)
		{
			if (item.FinalizationDependency)
			{
				enkiDeleteDependency(m_cpu, item.FinalizationDependency);
			}
		}
		if (m_finalizeGate)
		{
			enkiDeleteTaskSet(m_cpu, m_finalizeGate);
		}
	}

	void SceneLoadRun::ReleaseResourceWork() noexcept
	{
		if (m_manifestComplete)
		{
			enkiDeleteCompletionAction(m_io, m_manifestComplete);
		}
		if (m_readManifest)
		{
			enkiDeletePinnedTask(m_io, m_readManifest);
		}
		for (auto& item : m_items)
		{
			if (item.ReadComplete)
			{
				enkiDeleteCompletionAction(m_io, item.ReadComplete);
			}
		}
		if (m_finalizer)
		{
			enkiDeletePinnedTask(m_cpu, m_finalizer);
		}
		for (auto& item : m_items)
		{
			if (item.Decode)
			{
				enkiDeletePinnedTask(m_cpu, item.Decode);
			}
			if (item.Read)
			{
				enkiDeletePinnedTask(m_io, item.Read);
			}
		}
	}

	bool SceneLoadRun::IsCancelled() const noexcept
	{
		return m_stop.stop_requested() || m_parentStop.stop_requested();
	}

	void SceneLoadRun::Prepare()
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
		if (ioConfig.numTaskThreadsToCreate == 0 || cpuConfig.numTaskThreadsToCreate == 0)
		{
			throw Diagnostics::Error("Scene loading requires physical native I/O and CPU workers.");
		}
		PrepareFinalizer(cpuConfig.numExternalTaskThreads + 1);
		PrepareResourceWork(ioConfig, cpuConfig);
		PrepareFinalizationGate();
		if (!m_items.empty())
		{
			PrepareManifestRead(ioConfig.numExternalTaskThreads + 1);
		}
	}

	void SceneLoadRun::PrepareManifestRead(std::uint32_t worker)
	{
		m_readManifest = enkiCreatePinnedTask(m_io, ReadSceneManifest, worker);
		m_manifestComplete = enkiCreateCompletionAction(m_io, BeginResources, nullptr);
		if (!m_readManifest || !m_manifestComplete)
		{
			throw std::bad_alloc();
		}
		enkiSetArgsPinnedTask(m_readManifest, this);
		enkiSetParamsCompletionAction(m_manifestComplete, {this, nullptr, enkiGetCompletableFromPinnedTask(m_readManifest)});
	}

	void SceneLoadRun::PrepareFinalizer(std::uint32_t worker)
	{
		m_finalizer = enkiCreatePinnedTask(m_cpu, Finish, worker);
		if (!m_finalizer)
		{
			throw std::bad_alloc();
		}
		enkiSetArgsPinnedTask(m_finalizer, this);
	}

	void SceneLoadRun::PrepareResourceWork(const enkiTaskSchedulerConfig& ioConfig, const enkiTaskSchedulerConfig& cpuConfig)
	{
		for (auto& item : m_items)
		{
			const auto ioWorker = ioConfig.numExternalTaskThreads + 1 + static_cast<std::uint32_t>(item.Index % ioConfig.numTaskThreadsToCreate);
			const auto cpuWorker = cpuConfig.numExternalTaskThreads + 1 + static_cast<std::uint32_t>(item.Index % cpuConfig.numTaskThreadsToCreate);
			item.Read = enkiCreatePinnedTask(m_io, Read, ioWorker);
			item.Decode = enkiCreatePinnedTask(m_cpu, Decode, cpuWorker);
			item.ReadComplete = enkiCreateCompletionAction(m_io, Handoff, nullptr);
			if (!item.Read || !item.Decode || !item.ReadComplete)
			{
				throw std::bad_alloc();
			}
			enkiSetArgsPinnedTask(item.Read, &item);
			enkiSetArgsPinnedTask(item.Decode, &item);
			enkiSetParamsCompletionAction(item.ReadComplete, {&item, nullptr, enkiGetCompletableFromPinnedTask(item.Read)});
		}
	}

	void SceneLoadRun::PrepareFinalizationGate()
	{
		if (m_items.empty())
		{
			return;
		}
		m_finalizeGate = enkiCreateTaskSet(m_cpu, AdmitFinalizer);
		if (!m_finalizeGate)
		{
			throw std::bad_alloc();
		}
		enkiSetParamsTaskSet(m_finalizeGate, {this, 1, 1, 0});
		for (auto& item : m_items)
		{
			item.FinalizationDependency = enkiCreateDependency(m_cpu);
			if (!item.FinalizationDependency)
			{
				throw std::bad_alloc();
			}
			enkiSetDependency(item.FinalizationDependency, enkiGetCompletableFromPinnedTask(item.Decode), enkiGetCompletableFromTaskSet(m_finalizeGate));
		}
	}

	void SceneLoadRun::Submit()
	{
		m_bSubmitted = true;
		if (!m_io)
		{
			ReadManifest();
			for (auto& item : m_items)
			{
				ReadResources(item);
				DecodeResources(item);
			}
			Finalize();
			return;
		}
		if (m_items.empty())
		{
			enkiAddPinnedTask(m_cpu, m_finalizer);
			return;
		}
		enkiAddPinnedTask(m_io, m_readManifest);
	}

	void SceneLoadRun::ReadManifest() noexcept
	{
		if (m_items.empty() || IsCancelled())
		{
			return;
		}
		try
		{
			m_work->ReadManifest();
		}
		catch (...)
		{
			m_manifestFailure = std::current_exception();
		}
	}

	void SceneLoadRun::ReadResources(ResourceWork& item) noexcept
	{
		if (IsCancelled() || m_manifestFailure)
		{
			return;
		}
		try
		{
			m_work->ReadResources(item.Index);
		}
		catch (...)
		{
			item.Failure = std::current_exception();
		}
	}

	void SceneLoadRun::DecodeResources(ResourceWork& item) noexcept
	{
		if (!IsCancelled() && !m_manifestFailure && !item.Failure)
		{
			try
			{
				m_work->DecodeResources(item.Index);
			}
			catch (...)
			{
				item.Failure = std::current_exception();
			}
		}
		// A skipped or failed body still closes this admission's mapped inputs.
		m_work->ReleaseResources(item.Index);
	}

	void SceneLoadRun::Finalize() noexcept
	{
		auto status = SceneLoadStatus::Ready;
		const bool bFailed = std::any_of(m_items.begin(), m_items.end(), [](const ResourceWork& item) { return bool(item.Failure); });
		if (m_manifestFailure || bFailed)
		{
			status = SceneLoadStatus::Failed;
		}
		else if (IsCancelled())
		{
			status = SceneLoadStatus::Cancelled;
		}
		else
		{
			try
			{
				m_work->AssemblePayload();
			}
			catch (...)
			{
				m_finalFailure = std::current_exception();
				status = SceneLoadStatus::Failed;
			}
		}
		m_work->Status.store(status, std::memory_order_release);
	}

	void SceneLoadRun::Read(void* argument) noexcept
	{
		auto& item = *static_cast<ResourceWork*>(argument);
		item.Owner->ReadResources(item);
	}

	void SceneLoadRun::Decode(void* argument) noexcept
	{
		auto& item = *static_cast<ResourceWork*>(argument);
		item.Owner->DecodeResources(item);
	}

	void SceneLoadRun::Handoff(void* argument, std::uint32_t) noexcept
	{
		auto& item = *static_cast<ResourceWork*>(argument);
		enkiAddPinnedTask(item.Owner->m_cpu, item.Decode);
	}

	void SceneLoadRun::ReadSceneManifest(void* argument) noexcept
	{
		static_cast<SceneLoadRun*>(argument)->ReadManifest();
	}

	void SceneLoadRun::BeginResources(void* argument, std::uint32_t) noexcept
	{
		auto& run = *static_cast<SceneLoadRun*>(argument);
		for (const auto& item : run.m_items)
		{
			enkiAddPinnedTask(run.m_io, item.Read);
		}
	}

	void SceneLoadRun::Finish(void* argument) noexcept
	{
		static_cast<SceneLoadRun*>(argument)->Finalize();
	}

	void SceneLoadRun::AdmitFinalizer(std::uint32_t, std::uint32_t, std::uint32_t, void* argument) noexcept
	{
		auto& run = *static_cast<SceneLoadRun*>(argument);
		enkiAddPinnedTask(run.m_cpu, run.m_finalizer);
	}

	bool SceneLoadRun::IsSettled() const noexcept
	{
		if (m_work->Status.load(std::memory_order_acquire) == SceneLoadStatus::Pending)
		{
			return false;
		}
		if (!m_io)
		{
			return true;
		}
		if (!enkiIsPinnedTaskComplete(m_cpu, m_finalizer))
		{
			return false;
		}
		if (m_finalizeGate && !enkiIsTaskSetComplete(m_cpu, m_finalizeGate))
		{
			return false;
		}
		if (m_manifestComplete && !enkiIsCompletableComplete(m_io, enkiGetCompletableFromCompletionAction(m_manifestComplete)))
		{
			return false;
		}
		for (const auto& item : m_items)
		{
			if (!enkiIsCompletableComplete(m_io, enkiGetCompletableFromCompletionAction(item.ReadComplete)))
			{
				return false;
			}
		}
		return true;
	}

	void SceneLoadRun::Join() noexcept
	{
		if (!m_bSubmitted || !m_io)
		{
			return;
		}
		// Wait for each handoff before waiting on the work it submits.
		if (m_manifestComplete)
		{
			enkiWaitForPinnedTask(m_io, m_readManifest);
			enkiWaitForCompletable(m_io, enkiGetCompletableFromCompletionAction(m_manifestComplete));
		}
		for (const auto& item : m_items)
		{
			enkiWaitForPinnedTask(m_io, item.Read);
			enkiWaitForCompletable(m_io, enkiGetCompletableFromCompletionAction(item.ReadComplete));
			enkiWaitForPinnedTask(m_cpu, item.Decode);
		}
		if (m_finalizeGate)
		{
			enkiWaitForTaskSet(m_cpu, m_finalizeGate);
		}
		enkiWaitForPinnedTask(m_cpu, m_finalizer);
	}

	void SceneLoadRun::Cancel() noexcept
	{
		m_stop.request_stop();
	}

	SceneLoadCompletion SceneLoadRun::TakeCompletion()
	{
		SceneLoadCompletion completion;
		completion.RequestId = m_work->Package->RequestId;
		completion.Status = m_work->Status.load(std::memory_order_acquire);
		if (completion.Status == SceneLoadStatus::Ready)
		{
			completion.Package = std::move(m_work->Package);
		}
		else if (completion.Status == SceneLoadStatus::Cancelled)
		{
			completion.Diagnostic = "Scene load cancelled.";
		}
		else
		{
			completion.Diagnostic = DescribeFailure();
		}
		return completion;
	}

	std::string SceneLoadRun::DescribeFailure() const
	{
		auto failure = m_manifestFailure ? m_manifestFailure : m_finalFailure;
		if (!failure)
		{
			const auto item = std::find_if(m_items.begin(), m_items.end(), [](const ResourceWork& batch) { return bool(batch.Failure); });
			if (item != m_items.end())
			{
				failure = item->Failure;
			}
		}
		if (!failure)
		{
			return "Scene load failed without a diagnostic.";
		}
		try
		{
			std::rethrow_exception(failure);
		}
		catch (const std::exception& error)
		{
			return error.what();
		}
		catch (...)
		{
			return "Unknown scene load failure.";
		}
	}
}
