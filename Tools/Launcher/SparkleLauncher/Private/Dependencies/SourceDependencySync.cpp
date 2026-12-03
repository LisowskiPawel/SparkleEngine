#include "Dependencies/SourceDependencySync.h"

#include "Build/BuildWorkspaceFailure.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Dependencies/SourceDependencyCacheAccess.h"
#include "Operations/LauncherOperationProgress.h"
#include "SparkleLauncher/ToolResolver.h"
#include "SparkleLauncher/SourceDependencyState.h"
#include "ToolOutputPaths.h"
#include "Workspace/LauncherStatePaths.h"

#include <algorithm>
#include <atomic>
#include <future>
#include <mutex>
#include <utility>

namespace SparkleLauncher
{
	static BuildWorkspaceOperationStep MakeDependencyWorker(const BuildWorkspaceOperationPlan& plan, const SourceDependencyEntry& dependency)
	{
		const auto& root = plan.Request.WorkspaceRoot;
		const auto cache = SparkleTools::ResolveToolOutputPaths(root).DependencyCacheRoot;
		const auto build = cache.parent_path() / "_dependency-sync" / "recipes" / dependency.Id;
		Process::ChildProcessRequest request;
		request.ExecutablePath = plan.Toolchain.CMakePath;
		request.WorkingDirectory = root;
		request.LogPath = ResolveLauncherOperationLogPath(root, plan.Operation.Id, dependency.Id + ".txt");
		request.Arguments = {
		    "-G",
		    "Ninja",
		    "-DCMAKE_MAKE_PROGRAM=" + Strings::ToNarrow(plan.Toolchain.NinjaPath.generic_wstring()),
		    "-DGIT_EXECUTABLE=" + Strings::ToNarrow(plan.Toolchain.GitPath.generic_wstring()),
		    "-DSPARKLE_SOURCE_DEPENDENCY_WORKER=" + dependency.Id,
		    "-S",
		    Strings::ToNarrow((root / "CMake/Dependencies/Sync").generic_wstring()),
		    "-B",
		    Strings::ToNarrow(build.generic_wstring())};
		return {"sync", "Sync " + dependency.Label, std::move(request)};
	}

	void PrepareSourceDependencySync(BuildWorkspaceOperationPlan& plan)
	{
		plan.Toolchain.CMakePath = ResolveKnownTool(KnownTool::CMake).Path;
		plan.Toolchain.GitPath = ResolveKnownTool(KnownTool::Git).Path;
		plan.Toolchain.NinjaPath = ResolveKnownTool(KnownTool::Ninja).Path;
		if (plan.Toolchain.CMakePath.empty() || plan.Toolchain.GitPath.empty() || plan.Toolchain.NinjaPath.empty())
		{
			plan.ReadinessMessages.push_back("Sync Code requires CMake, Git and Ninja.");
			return;
		}
		const auto& selected = plan.Request.SourceDependencyId;
		for (const auto& dependency : GetSourceDependencies())
		{
			if (selected.empty() ? dependency.bEnabled : dependency.Id == selected)
			{
				plan.Steps.push_back(MakeDependencyWorker(plan, dependency));
			}
		}
		if (plan.Steps.empty())
		{
			plan.ReadinessMessages.push_back(selected.empty() ? "No source dependencies are enabled." : "Unknown source dependency: " + selected + ".");
			return;
		}
		plan.bCanRun = true;
	}

	static std::vector<Process::ChildProcessResult> SettleDependencyWorkers(
	    const std::vector<BuildWorkspaceOperationStep>& steps,
	    const Process::ChildProcessOutputCallback& output,
	    std::stop_token cancellation)
	{
		std::vector<Process::ChildProcessResult> results(steps.size());
		std::atomic_size_t next = 0;
		std::mutex progressMutex;
		std::size_t completed = 0;
		const auto work = [&]
		{
			while (!cancellation.stop_requested())
			{
				const auto index = next.fetch_add(1, std::memory_order_relaxed);
				if (index >= steps.size())
				{
					return;
				}
				auto request = steps[index].Request;
				request.Cancellation = cancellation;
				results[index] = Process::RunChildProcess(request);

				std::lock_guard lock(progressMutex);
				ReportOperationProgress(output, steps[index].DisplayName, ++completed, steps.size());
			}
		};

		std::vector<std::future<void>> workers;
		const auto count = std::min<std::size_t>(steps.size(), 4);
		for (std::size_t index = 0; index < count; ++index)
		{
			workers.push_back(std::async(std::launch::async, work));
		}
		for (auto& worker : workers)
		{
			worker.get();
		}
		return results;
	}

	OperationRecord RunSourceDependencySync(const BuildWorkspaceOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& output, std::stop_token cancellation)
	{
		const SourceDependencyCacheAccess writer(plan.Request.WorkspaceRoot, SourceDependencyCacheAccessMode::Write);
		if (!writer.IsAcquired())
		{
			SetOperationFailure(operation, OperationProblemKind::Prerequisite, writer.GetErrorMessage(), "Retry Sync Code when the cache is available.");
			MarkOperationFinished(operation, OperationStatus::Failed);
			return operation;
		}

		const auto results = SettleDependencyWorkers(plan.Steps, output, cancellation);
		if (cancellation.stop_requested())
		{
			SetOperationFailure(operation, OperationProblemKind::Cancellation, "Sync Code canceled.", "Run Sync again to finish the request.");
			MarkOperationFinished(operation, OperationStatus::Canceled);
			return operation;
		}
		for (std::size_t index = 0; index < results.size(); ++index)
		{
			const auto& result = results[index];
			if (!result.Succeeded())
			{
				const auto& step = plan.Steps[index];
				operation.LogPath = step.Request.LogPath;
				SetProcessOperationFailure(operation, result.StartFailure, MakeBuildWorkspaceFailureSummary(step, result), "Inspect the dependency log and retry Sync.");
				MarkOperationFinished(operation, OperationStatus::Failed, result.ExitCode);
				return operation;
			}
		}
		const auto& firstLog = plan.Steps.front().Request.LogPath;
		operation.LogPath = plan.Steps.size() == 1 ? firstLog : firstLog.parent_path();
		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
