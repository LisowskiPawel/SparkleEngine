#pragma once

#include <string>

namespace SparkleLauncher
{
	struct BuildToolchainStatus;
	struct BuildWorkspaceOperationRequest;

	struct CMakeBuildTree
	{
		std::string Incompatibility;
		bool bGenerated = false;
	};

	CMakeBuildTree InspectCMakeBuildTree(const BuildWorkspaceOperationRequest& request, const BuildToolchainStatus& toolchain);
}
