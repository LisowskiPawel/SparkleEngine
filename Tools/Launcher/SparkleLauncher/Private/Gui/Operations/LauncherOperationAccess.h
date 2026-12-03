#pragma once

namespace SparkleLauncher
{
	struct LauncherOperationRequest;

	struct OperationAccess
	{
		unsigned Reads = 0;
		unsigned Writes = 0;
	};

	OperationAccess ResolveOperationAccess(const LauncherOperationRequest& request);
	bool Conflicts(OperationAccess first, OperationAccess second);
}
