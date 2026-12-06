#include "Gui/Operations/LauncherOperationService.h"

#include "Gui/Operations/LauncherOperationAccess.h"

#include <algorithm>
#include <array>
#include <condition_variable>
#include <list>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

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
			OperationAccess Access;
			std::stop_source Stop;
			bool bRunning = false;
		};

		Implementation()
		{
			for (auto& worker : Workers)
			{
				worker = std::jthread([this](std::stop_token shutdown) { Work(shutdown); });
			}
		}

		~Implementation()
		{
			for (auto& worker : Workers)
			{
				worker.request_stop();
			}
			std::vector<std::stop_source> stops;
			{
				std::lock_guard lock(Mutex);
				for (const auto& run : Runs)
				{
					stops.push_back(run.Stop);
				}
			}
			for (auto& stop : stops)
			{
				stop.request_stop();
			}
		}

		static void Execute(Run& run)
		{
			try
			{
				if (run.Stop.stop_requested())
				{
					MarkOperationFinished(run.Record, OperationStatus::Canceled);
					return;
				}
				run.Start();
				if (run.Request.ConfirmedClean)
				{
					run.Record = RunLauncherOperationPlan(std::move(*run.Request.ConfirmedClean), run.Output, run.Stop.get_token());
				}
				else
				{
					const auto operationId = run.Request.OperationId.toStdString();
					run.Record = ExecuteLauncherOperation(operationId, run.Request.Inputs, run.Stop.get_token(), run.Output);
				}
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

		bool CanStart(const Run& candidate) const
		{
			if (candidate.bRunning)
			{
				return false;
			}
			if (candidate.Stop.stop_requested())
			{
				return true;
			}
			bool bEarlier = true;
			for (const auto& run : Runs)
			{
				if (&run == &candidate)
				{
					bEarlier = false;
				}
				else if ((bEarlier || run.bRunning) && Conflicts(run.Access, candidate.Access))
				{
					return false;
				}
			}
			return true;
		}

		void Work(std::stop_token shutdown)
		{
			for (;;)
			{
				std::list<Run>::iterator selected;
				{
					std::unique_lock lock(Mutex);
					Changed.wait(
					    lock,
					    shutdown,
					    [&]
					    {
						    selected = std::ranges::find_if(Runs, [this](const Run& run) { return CanStart(run); });
						    return selected != Runs.end();
					    });
					if (shutdown.stop_requested())
					{
						return;
					}
					selected->bRunning = true;
				}
				Execute(*selected);
				std::list<Run> settled;
				{
					std::lock_guard lock(Mutex);
					settled.splice(settled.begin(), Runs, selected);
				}
				Changed.notify_all();
				try
				{
					settled.front().Completion(std::move(settled.front().Record));
				}
				catch (...)
				{
				}
			}
		}

		std::mutex Mutex;
		std::condition_variable_any Changed;
		std::list<Run> Runs;
		std::array<std::jthread, 2> Workers;
	};

	LauncherOperationService::LauncherOperationService() :
	    m_implementation(std::make_unique<Implementation>())
	{
	}

	LauncherOperationService::~LauncherOperationService() = default;

	void LauncherOperationService::Launch(LauncherOperationRequest request, std::string title, StartCallback start, OutputCallback output, CompletionCallback completion)
	{
		auto& owner = *m_implementation;
		const auto id = request.RunId.isEmpty() ? request.OperationId.toStdString() : request.RunId.toStdString();
		const auto operationId = request.OperationId.toStdString();
		if (const auto* clean = std::get_if<MaintenanceOperationRequest>(&request.Inputs); clean && !request.ConfirmedClean)
		{
			request.ConfirmedClean.emplace(PlanLauncherOperation(operationId, *clean));
		}
		const auto access = ResolveOperationAccess(request);
		auto record = MakeOperationRecord(operationId, std::move(title));

		std::unique_lock lock(owner.Mutex);
		if (owner.Runs.size() == Implementation::MaximumRuns || std::ranges::find(owner.Runs, id, &Implementation::Run::Id) != owner.Runs.end())
		{
			lock.unlock();
			SetOperationFailure(record, OperationProblemKind::Prerequisite, "Launcher operation queue is full or already owns this run.", "Wait for a running operation to settle.");
			MarkOperationFinished(record, OperationStatus::Skipped);
			completion(std::move(record));
			return;
		}
		owner.Runs.push_back({id, std::move(request), std::move(record), std::move(start), std::move(output), std::move(completion), access, {}, false});
		lock.unlock();
		owner.Changed.notify_all();
	}

	bool LauncherOperationService::Cancel(std::string_view id) noexcept
	{
		auto& owner = *m_implementation;
		std::stop_source stop{std::nostopstate};
		{
			std::lock_guard lock(owner.Mutex);
			const auto run = std::ranges::find(owner.Runs, id, &Implementation::Run::Id);
			if (run != owner.Runs.end())
			{
				stop = run->Stop;
			}
		}
		if (!stop.stop_possible())
		{
			return false;
		}
		stop.request_stop();
		owner.Changed.notify_all();
		return true;
	}
}
