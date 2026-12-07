#pragma once

#include "Core/Public/Process/ChildProcess.h"

#include <stop_token>

namespace SparkleLauncher
{
	struct OperationRecord;

	Process::ChildProcessRequest PrepareOperationProcess(
	    Process::ChildProcessRequest request,
	    OperationRecord& operation,
	    const Process::ChildProcessOutputCallback& outputCallback,
	    std::stop_token cancellation);
}
