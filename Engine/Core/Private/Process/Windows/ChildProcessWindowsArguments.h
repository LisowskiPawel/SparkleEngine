#pragma once

#include "Process/ChildProcess.h"

namespace Process
{
	std::wstring BuildWindowsChildCommandLine(const ChildProcessRequest& request);
}
