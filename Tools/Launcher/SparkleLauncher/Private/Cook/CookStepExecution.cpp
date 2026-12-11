#include "Cook/CookStepExecution.h"

#include "Core/Public/Files/FileSetCommit.h"

#include <exception>
#include <system_error>
#include <utility>

namespace SparkleLauncher
{
	constexpr unsigned int kMissingRuntimeDependencyExitCode = 0xC0000135u;

	static std::string MakeCookFailureSummary(const CookOperationStep& step, const Process::ChildProcessResult& result)
	{
		if (!result.FailureReason.empty())
		{
			return result.FailureReason;
		}

		if (static_cast<unsigned int>(result.ExitCode) == kMissingRuntimeDependencyExitCode)
		{
			if (step.Scope == CookWorkspaceScope::Shaders)
			{
				return "ShaderCompiler could not start because its runtime support bundle is incomplete.";
			}
			return "A required runtime DLL is missing for this cooking tool.";
		}

		return step.DisplayName + " failed.";
	}

	static std::string CookRecoveryAction(const CookOperationStep& step)
	{
		if (step.Scope == CookWorkspaceScope::Shaders)
		{
			return "Correct the first ShaderCompiler error in the log, rebuild Cooking Tools if shader registration code changed, then "
			       "retry Cook Shaders.";
		}
		return "Correct the first error in the named log, then retry this cook operation.";
	}

	static bool CleanCookedOutput(const std::filesystem::path& path, OperationRecord& operation)
	{
		std::error_code error;
		if (!std::filesystem::exists(path, error))
		{
			return true;
		}

		std::filesystem::remove_all(path, error);
		if (!error)
		{
			return true;
		}

		SetOperationFailure(
		    operation,
		    OperationProblemKind::Filesystem,
		    "Failed to clean cooked output scope: " + path.string(),
		    "Close processes using the cooked output, verify write permission for that path, then retry.");
		MarkOperationFinished(operation, OperationStatus::Failed, std::nullopt);
		return false;
	}

	static Process::ChildProcessResult RunCookProcess(const CookOperationStep& step, Process::ChildProcessRequest& request, std::stop_token cancellation)
	{
		if ((step.Scope != CookWorkspaceScope::Textures && step.Scope != CookWorkspaceScope::SceneAssets) || !cancellation.stop_possible())
		{
			request.Cancellation = cancellation;
			return Process::RunChildProcess(request);
		}

		try
		{
			Files::FileSetCommit commit;
			request.Environment.push_back({Files::FileSetCommitVariable, commit.Name()});
			std::stop_source processStop;
			request.Cancellation = processStop.get_token();
			Process::ChildProcessResult result;
			{
				const std::stop_callback stop(
				    cancellation,
				    [&]() noexcept
				    {
					    if (commit.RequestStop())
					    {
						    processStop.request_stop();
					    }
				    });
				result = Process::RunChildProcess(request);
			}
			result.bCancelled |= !result.Succeeded() && commit.IsCanceled();
			return result;
		}
		catch (const std::exception& error)
		{
			return {.FailureReason = error.what()};
		}
	}

	void FinishCanceledCookStep(OperationRecord& operation, std::string summary, std::optional<int> exitCode)
	{
		SetOperationFailure(operation, OperationProblemKind::Cancellation, std::move(summary), "Run the cook operation again when ready.");
		MarkOperationFinished(operation, OperationStatus::Canceled, exitCode);
	}

	static void FinishFailedCookTool(OperationRecord& operation, const CookOperationStep& step, const Process::ChildProcessResult& result)
	{
		if (result.bCancelled)
		{
			const auto summary = result.FailureReason.empty() ? step.DisplayName + " was canceled." : result.FailureReason;
			FinishCanceledCookStep(operation, summary, result.ExitCode);
			return;
		}

		const auto summary = MakeCookFailureSummary(step, result);
		const auto recovery = CookRecoveryAction(step);
		SetProcessOperationFailure(operation, result.StartFailure, summary, recovery);
		MarkOperationFinished(operation, OperationStatus::Failed, result.ExitCode);
	}

	static bool AcceptShaderExport(OperationRecord& operation, const Process::ChildProcessResult& result, bool bRequireExport)
	{
		operation.ShaderExportPath = ReadProcessOutputPath(result.CapturedOutput, "SPARKLE_SHADER_EXPORT ");
		if (!bRequireExport || !operation.ShaderExportPath.empty())
		{
			return true;
		}

		SetOperationFailure(
		    operation,
		    OperationProblemKind::OutputValidation,
		    "ShaderCompiler did not report a published shader export.",
		    "Rebuild Cooking Tools and retry Cook Shaders with shader symbols enabled.");
		MarkOperationFinished(operation, OperationStatus::Failed);
		return false;
	}

	bool ExecuteCookStep(const CookOperationStep& step, bool bRequireShaderExport, OperationRecord& operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		if (!step.Scope)
		{
			return CleanCookedOutput(step.DestructivePath, operation);
		}

		Process::ChildProcessRequest request = step.Request;
		AppendProcessOutputCallback(request, outputCallback);
		operation.LogPath = request.LogPath;

		const auto result = RunCookProcess(step, request, cancellation);
		if (!result.Succeeded())
		{
			FinishFailedCookTool(operation, step, result);
			return false;
		}
		return step.Scope != CookWorkspaceScope::Shaders || AcceptShaderExport(operation, result, bRequireShaderExport);
	}
}
