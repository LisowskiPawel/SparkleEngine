#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Application/Public/EditorApplicationLaunch.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <system_error>

static ConsoleOutputRecord RecompileShaders(bool bGenerateSymbols, std::stop_token cancellation)
{
	const auto& workspace = Filesystem::GetWorkspaceRootPath();
	const auto outputs = SparkleTools::ResolveToolOutputPaths(workspace);
	Process::ChildProcessRequest request;
	request.ExecutablePath = outputs.ToolBinaryDirectory("ShaderCompiler", SPARKLE_EDITOR_TOOL_PROFILE) / "ShaderCompiler.exe";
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
		return ConsoleOutputRecord::Success(bGenerateSymbols ? "Shaders recompiled with private symbols. See ShaderCompile.txt for the export path." : "Shaders recompiled.");
	}
	if (result.bExecutableNotFound)
	{
		return ConsoleOutputRecord::Error("Build ShaderCompiler for " SPARKLE_EDITOR_TOOL_PROFILE " before recompiling from Editor. " + result.FailureReason);
	}

	const auto log = Strings::ToNarrow(request.LogPath.wstring());
	const auto& output = result.CapturedOutput;
	constexpr std::size_t kMaxOutputBytes = 2048;
	const auto tail = output.substr(output.size() > kMaxOutputBytes ? output.size() - kMaxOutputBytes : 0);
	return ConsoleOutputRecord::Error("Shader compilation failed; see " + log + ".\n" + result.FailureReason + "\n" + tail);
}

int wmain()
{
	const auto workspaceRoot = Filesystem::ResolveWorkspaceRootPath();
	SparkleTools::InitializeShowcasePaths(workspaceRoot);
	std::error_code error;
	if (std::filesystem::is_regular_file(Filesystem::GetWorkspaceRootPath() / "CMakeLists.txt", error))
	{
		return RunEditorApplication(RecompileShaders);
	}
	return RunEditorApplication();
}
