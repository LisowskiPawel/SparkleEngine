#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Application/Public/GameApplicationLaunch.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

int main()
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	return RunGameApplication();
}
