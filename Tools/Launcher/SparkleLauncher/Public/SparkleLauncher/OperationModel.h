#pragma once

#include "Core/Public/Process/ChildProcess.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace SparkleLauncher
{
	enum class OperationStatus : std::uint8_t
	{
		Pending,
		Running,
		Succeeded,
		Failed,
		Skipped,
		Canceled
	};

	enum class OperationProblemKind : std::uint8_t
	{
		None,
		Prerequisite,
		Planning,
		ProcessStart,
		ToolExecution,
		OutputValidation,
		Filesystem,
		Internal,
		Cancellation
	};

	struct OperationFailure final
	{
		OperationProblemKind Kind = OperationProblemKind::None;
		std::string Summary;
		std::string ExpectedAction;
	};

	struct OperationRecord
	{
		std::string Id;
		std::string DisplayName;
		OperationStatus Status = OperationStatus::Pending;
		std::filesystem::path LogPath;
		std::optional<int> ExitCode;
		std::optional<OperationFailure> Failure;
	};

	void MarkOperationFinished(OperationRecord& operation, OperationStatus status, std::optional<int> exitCode = std::nullopt);
	void SetOperationFailure(OperationRecord& operation, OperationProblemKind kind, std::string summary, std::string expectedAction);
	void SetProcessOperationFailure(OperationRecord& operation, Process::ChildProcessStartFailure startFailure, std::string summary, std::string retryAction);
	std::string ToString(OperationStatus status);
	std::string ToString(OperationProblemKind kind);
}
