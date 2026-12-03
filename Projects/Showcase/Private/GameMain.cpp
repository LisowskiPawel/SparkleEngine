#include "Core/Public/Paths/FileSystemPaths.h"
#include "GameApplicationLaunch.h"

int main()
{
	Filesystem::InitializeContentPaths(Filesystem::ResolveWorkspaceRootPath());
	return RunGameApplication();
}
