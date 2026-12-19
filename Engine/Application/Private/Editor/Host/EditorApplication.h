#pragma once

#include "Editor/Capture/EditorViewportCaptureCoordinator.h"
#include "Editor/Shaders/EditorShaderCompileOperation.h"
#include "Game/GameApplication.h"

#include <memory>
#include <optional>
#include <stop_token>

class UI;

class EditorApplication final
{
public:
	EditorApplication();
	~EditorApplication();
	void Run(EditorShaderCompileAction compileShaders);

private:
	void InitializeUi();
	void Restart();
	RenderViewCameraData UpdateViewportCamera();
	void UpdateViewportCapture(Renderer& renderer);
	void RequestViewportCapture(Renderer& renderer);
	void UpdateShaderCompilation(Renderer& renderer);
	void ReloadShadersOnRequest(Renderer& renderer);
	void RenderEditorFrame(Renderer& renderer);

	GameApplication m_game;
	std::unique_ptr<UI> m_ui;
	std::stop_source m_operationStop;
	EditorViewportCaptureCoordinator m_viewportCapture;
	std::optional<EditorShaderCompileOperation> m_shaderCompile;
};
