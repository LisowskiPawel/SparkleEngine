#include "Core/Public/Paths/FileSystemPaths.h"
#include "GameApplicationLaunch.h"
#include "ToolOutputPaths.h"

int main()
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	return RunGameApplication();
}
