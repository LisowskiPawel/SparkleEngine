#pragma once

#include "SparkleLauncher/CookOperations.h"

#include <optional>
#include <stop_token>
#include <string>

namespace SparkleLauncher
{
	void FinishCanceledCookStep(OperationRecord& operation, std::string summary, std::optional<int> exitCode = std::nullopt);

	bool ExecuteCookStep(const CookOperationStep& step, bool bRequireShaderExport, OperationRecord& operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation);
}
