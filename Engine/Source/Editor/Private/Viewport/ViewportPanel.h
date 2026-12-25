// The editor viewport: where the user flies through the level and sees what the renderer produced.

#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "Editor/Public/ExternalCapture/EditorExternalCaptureCommands.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraInput.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "Viewport/EditorViewportSettings.h"
#include "Icons/EditorIconService.h"

#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>

class WorldReadView;

class ViewportPanel final
{
public:
	ViewportPanel(InputSystem& inputSystem, const CVarControlExecutor& variables, EditorExternalCaptureCommands capture);

	ViewportPanel(const ViewportPanel&) = delete;
	ViewportPanel& operator=(const ViewportPanel&) = delete;

	// Flies the editor camera from this frame's input and returns the camera the viewport renders through.
	RenderViewCameraData UpdateCamera(const WorldReadView& world, float deltaSeconds);

	const ViewportRenderRequest& GetRenderRequest() const noexcept { return m_renderRequest; }

	void Draw(const ImVec2& position, const ImVec2& size, std::string_view levelName, const ViewportPresentationSnapshot& presentation, bool bDisableInteraction);

private:
	void SynchronizeWorld(const WorldReadView& world) noexcept;
	void DrawToolbar(float width, std::string_view levelName, std::uint64_t displayedGeneration, bool bDisableInteraction);
	void DrawViewportSurface(const ViewportPresentationSnapshot& presentation, bool bDisableInteraction);
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;

	EditorViewportSettings m_settings;
	InputSystem& m_inputSystem;
	CameraInput m_cameraInput;
	CameraNavigationState m_navigation;
	RenderViewCameraData m_camera;
	std::optional<std::uint64_t> m_worldGeneration;
	const CVarControlExecutor& m_variables;
	std::string m_showError;
	ViewportRenderRequest m_renderRequest{.ViewportId = 1, .Generation = 1, .ViewKind = RenderViewKind::Scene, .Extent = {1280u, 720u}};
	EditorExternalCaptureCommands m_externalCapture;
	EditorIconService m_captureIcon;
};
