#include "Build/BuildWorkspaceFailure.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"

#include <sstream>
#include <string_view>

namespace SparkleLauncher
{
	static std::string ExtractCMakeFailureDetail(std::string_view text)
	{
		std::istringstream stream{std::string(text)};
		for (std::string line; std::getline(stream, line);)
		{
			const std::string trimmedLine = Strings::TrimCopy(line);
			const bool bLocationError = trimmedLine.starts_with("CMake Error at ");
			const bool bInlineError = trimmedLine.starts_with("CMake Error:");
			if (!bLocationError && !bInlineError)
			{
				continue;
			}

			// Inline errors already contain the cause; location headers introduce a following message block.
			if (bInlineError)
			{
				const std::string detail = Strings::TrimCopy(std::string_view(trimmedLine).substr(std::string_view("CMake Error:").size()));
				if (!detail.empty())
				{
					return detail;
				}
			}

			std::string detail;
			while (std::getline(stream, line))
			{
				const std::string candidate = Strings::TrimCopy(line);
				const bool bCallStack = candidate.starts_with("Call Stack");
				const bool bBlankLine = candidate.empty();
				const bool bEndOfMessage = bBlankLine && !detail.empty();
				if (bCallStack || bEndOfMessage)
				{
					break;
				}
				if (bBlankLine)
				{
					continue;
				}
				if (!detail.empty())
				{
					detail.push_back(' ');
				}
				detail += candidate;
			}
			return detail.empty() ? trimmedLine : detail;
		}
		return {};
	}

	static std::string ExtractBuildFailureDetail(std::string_view text)
	{
		std::istringstream stream{std::string(text)};
		for (std::string line; std::getline(stream, line);)
		{
			const std::string trimmedLine = Strings::TrimCopy(line);
			const bool bNativeBuildError = trimmedLine.find(": error ") != std::string::npos;
			const bool bMsvcError = trimmedLine.find(" error C") != std::string::npos;
			const bool bCompilerError = bNativeBuildError || bMsvcError;
			const bool bFatalError = trimmedLine.find("fatal error") != std::string::npos;
			if (bCompilerError || bFatalError)
			{
				return trimmedLine;
			}
		}

		return {};
	}

	static std::string ExtractFailureDetail(const BuildWorkspaceOperationStep& step, const Process::ChildProcessResult& result)
	{
		std::string logText;
		std::string_view text = result.CapturedOutput;
		const bool bHasCapturedOutput = !text.empty();
		const bool bHasLog = !step.Request.LogPath.empty();
		if (!bHasCapturedOutput && bHasLog)
		{
			std::string readError;
			Files::TryReadAllText(step.Request.LogPath, logText, readError);
			text = logText;
		}

		const bool bConfigureStep = step.Id == "configure";
		const bool bSyncStep = step.Id == "sync";
		if (bConfigureStep || bSyncStep)
		{
			return ExtractCMakeFailureDetail(text);
		}
		if (step.Id == "build")
		{
			return ExtractBuildFailureDetail(text);
		}

		return {};
	}

	std::string MakeBuildWorkspaceFailureSummary(const BuildWorkspaceOperationStep& step, const Process::ChildProcessResult& result)
	{
		if (!result.FailureReason.empty())
		{
			return result.FailureReason;
		}
		const std::string detail = ExtractFailureDetail(step, result);
		if (step.Id == "configure")
		{
			return detail.empty() ? "Generate build files failed." : "Generate build files failed: " + detail;
		}
		if (step.Id == "build")
		{
			return detail.empty() ? "Build targets failed." : "Build targets failed: " + detail;
		}
		return detail.empty() ? step.DisplayName + " failed." : step.DisplayName + " failed: " + detail;
	}

	std::string BuildWorkspaceRecoveryAction(const BuildWorkspaceOperationStep& step)
	{
		if (step.Id == "configure")
		{
			return "Correct the first configure or dependency error in the named log, then retry Generate Build Files.";
		}
		if (step.Id == "build")
		{
			return "Correct the first compiler, linker, or tool error in the named log, then retry this build.";
		}
		return "Correct the first tool error in the named log, then retry this operation.";
	}

}
