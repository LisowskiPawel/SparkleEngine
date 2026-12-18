#include "SparkleLauncher/LauncherProcess.h"

#include <utility>

namespace SparkleLauncher
{
	void AppendProcessOutputCallback(Process::ChildProcessRequest& request, Process::ChildProcessOutputCallback callback)
	{
		if (!callback)
		{
			return;
		}
		if (!request.OutputCallback)
		{
			request.OutputCallback = std::move(callback);
			return;
		}

		Process::ChildProcessOutputCallback existingCallback = std::move(request.OutputCallback);

		request.OutputCallback = [existingCallback = std::move(existingCallback), callback = std::move(callback)](std::string_view output)
		{
			existingCallback(output);
			callback(output);
		};
	}

}
