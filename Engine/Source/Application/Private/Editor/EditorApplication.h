// The editor product: the editor UI running over the engine loop, with the background jobs that UI starts.

#pragma once

#include "Application/Public/EditorApplicationLaunch.h"
#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Editor/EditorBackgroundJob.h"
#include "Editor/Public/EditorUi.h"

class EngineLoop;

class EditorApplication final
{
public:
	// The engine loop outlives the editor and already has a renderer.
	EditorApplication(EngineLoop& engine, EditorShaderCompileAction compileShaders);

	void Run();

private:
	EditorHostServices BindHostServices();
	void ReportFinishedJobs();
	void SimulateFrame();
	void RenderFrame();

	ConsoleVariableControlResult ExecuteConsoleVariables(ConsoleVariableControlRequest request);
	ConsoleOutputRecord StartShaderCompile(bool bGenerateSymbols);
	void StartViewportCapture();
	bool ReloadShaders();
	void Restart();

	EngineLoop& m_engine;
	EditorShaderCompileAction m_compileShaders;
	EditorBackgroundJob m_shaderCompile;
	EditorBackgroundJob m_viewportCapture;

	// Declared last: the UI calls back into this object, and is destroyed before the jobs it started.
	EditorUi m_ui;
};
