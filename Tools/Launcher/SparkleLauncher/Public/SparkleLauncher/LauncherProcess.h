#pragma once

#include "Core/Public/Process/ChildProcess.h"

namespace SparkleLauncher
{
	void AppendProcessOutputCallback(Process::ChildProcessRequest& request, Process::ChildProcessOutputCallback callback);
}
