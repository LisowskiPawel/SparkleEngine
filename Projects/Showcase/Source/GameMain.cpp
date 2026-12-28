// The Showcase Game product: the game application bound to the Showcase project.

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Application/Public/GameApplicationLaunch.h"
#include "Workspace/Public/ToolOutputPaths.h"

int main()
{
	const auto workspaceRoot = Filesystem::ResolveWorkspaceRootPath();
	SparkleTools::InitializeShowcasePaths(workspaceRoot);
	return RunGameApplication();
}
