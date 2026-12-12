#pragma once
#include "Process/Windows/ChildProcessWindows.h"

namespace Process
{
	bool CreateChildOutputPipe(WindowsProcessHandle& readPipe, WindowsProcessHandle& writePipe, ChildProcessResult& result);
}
