#include "Dependencies/SourceDependencySync.h"

#include "Workspace/LauncherProductPaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Dependencies/SourceDependencyCacheAccess.h"
#include "SparkleLauncher/ToolResolver.h"
#include "SparkleLauncher/SourceDependencyState.h"
#include "ToolOutputPaths.h"
#include "Workspace/LauncherStatePaths.h"

#include <algorithm>
#include <atomic>
#include <future>
#include <utility>

namespace SparkleLauncher
{
	static Process::ChildProcessRequest MakeDependencyWorker(
	    const std::filesystem::path& root,
	    const SourceDependencyEntry& dependency,
	    const std::filesystem::path& cmake,
	    const std::filesystem::path& git,
	    const std::filesystem::path& ninja)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(root, "");
		const auto build = SparkleTools::ThirdPartyBuildDirectory(outputs.BuildRoot) / "Sync" / dependency.Id;
		Process::ChildProcessRequest request;
		request.ExecutablePath = cmake;
		request.WorkingDirectory = root;
		request.LogPath = ResolveLauncherOperationLogPath(root, SourceDependencySync.Id, dependency.Id + ".txt");
		request.Arguments = {
		    "-G",
		    "Ninja",
		    "-DCMAKE_MAKE_PROGRAM=" + Strings::ToNarrow(ninja.generic_wstring()),
		    "-DGIT_EXECUTABLE=" + Strings::ToNarrow(git.generic_wstring()),
		    "-DSPARKLE_SOURCE_DEPENDENCY_WORKER=" + dependency.Id,
		    "-S",
		    Strings::ToNarrow((root / "CMake/Dependencies/Sync").generic_wstring()),
		    "-B",
		    Strings::ToNarrow(build.generic_wstring())};
		return request;
	}

	SourceDependencySyncPlan PlanLauncherOperation(std::string_view operationId, const SourceDependencySyncRequest& request)
	{
		SourceDependencySyncPlan plan{.Operation = MakeOperationRecord(std::string(operationId), std::string(SourceDependencySync.DisplayName)), .WorkspaceRoot = request.WorkspaceRoot};
		if (operationId != SourceDependencySync.Id)
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Unknown dependency sync operation.", "Choose Sync Code.");
			return plan;
		}
		if (!HasBuildSources(request.WorkspaceRoot))
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Prerequisite, "Sync Code requires the workspace CMakeLists.txt.", "Use the matching source checkout to sync dependencies.");
			return plan;
		}

		const auto cmake = ResolveKnownTool(KnownTool::CMake).Path;
		const auto git = ResolveKnownTool(KnownTool::Git).Path;
		const auto ninja = ResolveKnownTool(KnownTool::Ninja).Path;
		if (cmake.empty() || git.empty() || ninja.empty())
		{
			plan.ReadinessMessages.push_back("Sync Code requires CMake, Git and Ninja.");
			return plan;
		}
		const auto& selected = request.SourceDependencyId;
		for (const auto& dependency : GetSourceDependencies())
		{
			if (selected.empty() ? dependency.bEnabled : dependency.Id == selected)
			{
				plan.Workers.push_back(MakeDependencyWorker(request.WorkspaceRoot, dependency, cmake, git, ninja));
			}
		}

		plan.bCanRun = !plan.Workers.empty();
		if (!plan.bCanRun)
		{
			plan.ReadinessMessages.push_back(selected.empty() ? "No source dependencies are enabled." : "Unknown source dependency: " + selected + ".");
		}
		return plan;
	}

	static std::vector<Process::ChildProcessResult> SettleDependencyWorkers(const std::vector<Process::ChildProcessRequest>& steps, std::stop_token cancellation)
	{
		std::vector<Process::ChildProcessResult> results(steps.size());
		std::atomic_size_t next = 0;
		const auto work = [&]
		{
			while (!cancellation.stop_requested())
			{
				const auto index = next.fetch_add(1, std::memory_order_relaxed);
				if (index >= steps.size())
				{
					return;
				}
				auto request = steps[index];
				request.Cancellation = cancellation;
				results[index] = Process::RunChildProcess(request);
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

	OperationRecord RunLauncherOperationPlan(SourceDependencySyncPlan plan, const Process::ChildProcessOutputCallback&, std::stop_token cancellation)
	{
		auto operation = std::move(plan.Operation);
		MarkOperationStarted(operation);
		const SourceDependencyCacheAccess writer(plan.WorkspaceRoot, SourceDependencyCacheAccessMode::Write);
		if (!writer.IsAcquired())
		{
			SetOperationFailure(operation, OperationProblemKind::Prerequisite, writer.GetErrorMessage(), "Retry Sync Code when the cache is available.");
			MarkOperationFinished(operation, OperationStatus::Failed);
			return operation;
		}

		const auto results = SettleDependencyWorkers(plan.Workers, cancellation);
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
				const auto& step = plan.Workers[index];
				operation.LogPath = step.LogPath;
				const auto summary = result.FailureReason.empty() ? "Sync failed for " + step.LogPath.stem().string() + "." : result.FailureReason;
				SetProcessOperationFailure(operation, result.StartFailure, summary, "Inspect the dependency log and retry Sync.");
				MarkOperationFinished(operation, OperationStatus::Failed, result.ExitCode);
				return operation;
			}
		}
		const auto& firstLog = plan.Workers.front().LogPath;
		operation.LogPath = plan.Workers.size() == 1 ? firstLog : firstLog.parent_path();
		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
