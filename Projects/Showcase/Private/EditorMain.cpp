#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "EditorApplicationLaunch.h"
#include "ToolOutputPaths.h"

#include <system_error>

static ConsoleCommandResult RecompileShaders(bool bGenerateSymbols, std::stop_token cancellation)
{
	const auto& workspace = Filesystem::GetWorkspaceRootPath();
	const auto outputs = SparkleTools::ResolveToolOutputPaths(workspace);
	const auto shaderCompiler = outputs.ToolTargetOutputs("ShaderCompiler", SPARKLE_EDITOR_TOOL_PROFILE);
	Process::ChildProcessRequest request;
	request.ExecutablePath = shaderCompiler.BinaryDirectory / "ShaderCompiler.exe";
	request.WorkingDirectory = SparkleTools::ShowcaseDirectory(workspace);
	request.LogPath = Filesystem::GetProductUserStatePaths().LogsRoot / "ShaderCompile.txt";
	request.Cancellation = cancellation;
	request.Arguments = {"cook"};
	if (bGenerateSymbols)
	{
		request.Arguments.push_back("--debug-info");
	}

	const auto result = Process::RunChildProcess(request);
	if (result.Succeeded())
	{
		return ConsoleCommandResult::Success(bGenerateSymbols ? "Shaders recompiled with private symbols. See ShaderCompile.txt for the export path." : "Shaders recompiled.");
	}
	if (result.StartFailure == Process::ChildProcessStartFailure::ExecutableNotFound)
	{
		return ConsoleCommandResult::Error("Build ShaderCompiler for " SPARKLE_EDITOR_TOOL_PROFILE " before recompiling from Editor. " + result.FailureReason);
	}

	const auto log = Strings::ToNarrow(request.LogPath.wstring());
	const auto& output = result.CapturedOutput;
	constexpr std::size_t kMaxOutputBytes = 2048;
	const auto tail = output.substr(output.size() > kMaxOutputBytes ? output.size() - kMaxOutputBytes : 0);
	return ConsoleCommandResult::Error("Shader compilation failed; see " + log + ".\n" + result.FailureReason + "\n" + tail);
}

int wmain()
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	std::error_code error;
	if (std::filesystem::is_regular_file(Filesystem::GetWorkspaceRootPath() / "CMakeLists.txt", error))
	{
		return RunEditorApplication(RecompileShaders);
	}
	return RunEditorApplication();
}
