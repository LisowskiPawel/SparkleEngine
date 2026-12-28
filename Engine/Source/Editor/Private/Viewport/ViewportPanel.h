// The editor viewport: where the user flies through the level and sees what the renderer produced.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Camera/CameraInput.h"
#include "GameFramework/Public/Camera/CameraNavigation.h"
#include "Viewport/EditorViewportSettings.h"
#include "Icons/EditorIconButton.h"

#include <imgui.h>
#include <string>
#include <string_view>

class Renderer;
class WorldReadView;

class ViewportPanel final
{
public:
	// The input system, the executor and the renderer outlive the panel.
	ViewportPanel(InputSystem& inputSystem, const ConsoleVariableControlExecutor& variables, Renderer& renderer);

	ViewportPanel(const ViewportPanel&) = delete;
	ViewportPanel& operator=(const ViewportPanel&) = delete;

	// Starts the editor camera where the level's own camera looks from.
	void MoveToLevelCamera(const WorldReadView& world) noexcept;

	// Flies the editor camera from this frame's input and returns the camera the viewport renders through.
	RenderViewCameraData UpdateCamera(const WorldReadView& world, float deltaSeconds);

	const ViewportRenderRequest& GetRenderRequest() const noexcept { return m_renderRequest; }

	void Draw(const ImVec2& position, const ImVec2& size, std::string_view levelName, const ViewportPresentationSnapshot& presentation);

	// The smallest width and height the viewport asks the renderer for.
	static constexpr float MinimumExtent = 64.0f;

private:
	void DrawToolbar(float width, std::string_view levelName, std::uint64_t displayedGeneration);
	void DrawCameraProperties();
	void DrawViewModeMenu(bool bCompact);
	void DrawShowMenu();
	void DrawTimeOfDaySlider();

	void DrawViewportSurface(const ViewportPresentationSnapshot& presentation);
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;

	EditorViewportSettings m_settings;
	InputSystem& m_inputSystem;
	CameraInput m_cameraInput;
	CameraNavigationState m_navigation;
	RenderViewCameraData m_camera;
	const ConsoleVariableControlExecutor& m_variables;
	std::string m_showError;
	ViewportRenderRequest m_renderRequest{.ViewportId = 1, .Generation = 1, .Extent = {1280u, 720u}};
	Renderer& m_renderer;
	EditorIconButton m_captureIcon;
};
