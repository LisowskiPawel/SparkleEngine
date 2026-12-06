#include "Cli/ShaderCompilerCli.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolMain.h"

static int RunShaderCompilerWithContentRoots(int argc, char** argv)
{
	std::string cookedRoot;
	if (Environment::TryGetVariable("SPARKLE_SHADER_COOKED_ROOT", cookedRoot) && !cookedRoot.empty())
	{
		Filesystem::InitializeContentPaths(Filesystem::ResolveWorkspaceRootPath(), Strings::ToWide(cookedRoot));
	}
	return RunShaderCompiler(argc, argv);
}

int main(int argc, char** argv)
{
	return SparkleTools::RunToolMain(argc, argv, RunShaderCompilerWithContentRoots);
}
