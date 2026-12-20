#include "App/TextureCookerApplication.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

int main()
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	return SparkleTools::RunToolMain(RunTextureCooker);
}
