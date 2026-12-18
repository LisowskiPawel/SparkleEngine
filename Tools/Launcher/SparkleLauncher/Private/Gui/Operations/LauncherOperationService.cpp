#include "Gui/Operations/LauncherOperationService.h"

#include <algorithm>
#include <condition_variable>
#include <list>
#include <mutex>
#include <thread>
#include <utility>

namespace SparkleLauncher
{
	struct LauncherOperationService::Implementation final
	{
		static constexpr std::size_t MaximumRuns = 16;

		struct Run
		{
			std::string Id;
			LauncherOperationRequest Request;
			OperationRecord Record;
			StartCallback Start;
			OutputCallback Output;
			CompletionCallback Completion;
			std::stop_source Stop;
			bool bRunning = false;
		};

		~Implementation()
		{
			Worker.request_stop();
			std::stop_source stop{std::nostopstate};
			{
				std::lock_guard lock(Mutex);
				if (!Runs.empty() && Runs.front().bRunning)
				{
					stop = Runs.front().Stop;
				}
			}
			stop.request_stop();
		}

		static void Execute(Run& run)
		{
			try
			{
				run.Start();
				run.Record = ExecuteLauncherOperation(run.Request.Inputs, run.Stop.get_token(), run.Output);
			}
			catch (const std::exception& error)
			{
				try
				{
					SetOperationFailure(run.Record, OperationProblemKind::Internal, error.what(), "Resolve the reported error, then retry.");
				}
				catch (...)
				{
				}
				MarkOperationFinished(run.Record, OperationStatus::Failed);
			}
			catch (...)
			{
				MarkOperationFinished(run.Record, OperationStatus::Failed);
			}
		}

		static void Complete(Run& run)
		{
			try
			{
				run.Completion(std::move(run.Record));
			}
			catch (...)
			{
			}
		}

		void Work(std::stop_token shutdown)
		{
			for (;;)
			{
				std::unique_lock lock(Mutex);
				Changed.wait(lock, shutdown, [this]() { return !Runs.empty(); });
				if (shutdown.stop_requested())
				{
					return;
				}

				// Sync writes the launch catalog. Each operation also owns its log until settlement.
				Run& run = Runs.front();
				run.bRunning = true;
				lock.unlock();
				Execute(run);
				lock.lock();
				Run settled = std::move(run);
				Runs.pop_front();
				lock.unlock();
				Complete(settled);
			}
		}

		std::mutex Mutex;
		std::condition_variable_any Changed;
		std::list<Run> Runs;
		std::jthread Worker{[this](std::stop_token shutdown) { Work(shutdown); }};
	};

	LauncherOperationService::LauncherOperationService() :
	    m_implementation(std::make_unique<Implementation>())
	{
	}

	LauncherOperationService::~LauncherOperationService() = default;

	void LauncherOperationService::Launch(LauncherOperationRequest request, StartCallback start, OutputCallback output, CompletionCallback completion)
	{
		auto& owner = *m_implementation;
		const auto id = request.RunId.toStdString();
		auto record = DescribeLauncherOperation(request.Inputs);

		std::unique_lock lock(owner.Mutex);
		if (owner.Runs.size() == Implementation::MaximumRuns || std::ranges::find(owner.Runs, id, &Implementation::Run::Id) != owner.Runs.end())
		{
			lock.unlock();
			SetOperationFailure(record, OperationProblemKind::Prerequisite, "Launcher operation queue is full or already owns this run.", "Wait for a running operation to settle.");
			MarkOperationFinished(record, OperationStatus::Skipped);
			completion(std::move(record));
			return;
		}
		owner.Runs.push_back({id, std::move(request), std::move(record), std::move(start), std::move(output), std::move(completion), {}, false});
		lock.unlock();
		owner.Changed.notify_one();
	}

	bool LauncherOperationService::Cancel(std::string_view id)
	{
		auto& owner = *m_implementation;
		std::unique_lock lock(owner.Mutex);
		const auto run = std::ranges::find(owner.Runs, id, &Implementation::Run::Id);
		if (run == owner.Runs.end())
		{
			return false;
		}
		if (run->bRunning)
		{
			auto stop = run->Stop;
			lock.unlock();
			stop.request_stop();
			return true;
		}

		// Queued work has touched no files, so it can settle while the worker is busy.
		auto canceled = std::move(*run);
		owner.Runs.erase(run);
		lock.unlock();
		SetOperationFailure(canceled.Record, OperationProblemKind::Cancellation, "The queued operation was canceled.", "Start the operation again when ready.");
		MarkOperationFinished(canceled.Record, OperationStatus::Canceled);
		Implementation::Complete(canceled);
		return true;
	}
}
