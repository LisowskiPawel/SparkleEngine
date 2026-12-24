#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "Editor/Public/ExternalCapture/EditorExternalCaptureCommands.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "Viewport/EditorViewportSettings.h"
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
  #include "Icons/EditorIconService.h"
#endif

#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>

class WorldReadView;
struct EngineRenderingSettingsState;

struct ViewportInputBounds final
{
	float Left;
	float Top;
	float Right;
	float Bottom;
};

class ViewportPanel final
{
public:
	ViewportPanel(const EngineRenderingSettingsState& defaults, const CVarControlExecutor& variables, EditorExternalCaptureCommands capture);

	ViewportPanel(const ViewportPanel&) = delete;
	ViewportPanel& operator=(const ViewportPanel&) = delete;

	RenderViewCameraData UpdateCamera(const WorldReadView& world, const CameraInputIntent& intent, float deltaSeconds);

	const ViewportRenderRequest& GetRenderRequest() const noexcept { return m_renderRequest; }

	std::optional<ViewportInputBounds> Draw(const ImVec2& position, const ImVec2& size, std::string_view levelName, const ViewportPresentationSnapshot& presentation, bool bDisableInteraction);

private:
	void SynchronizeWorld(const WorldReadView& world) noexcept;
	void DrawToolbar(float width, std::string_view levelName, std::uint64_t displayedGeneration, bool bDisableInteraction);
	std::optional<ViewportInputBounds> DrawViewportSurface(const ViewportPresentationSnapshot& presentation, bool bDisableInteraction);
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;

	EditorViewportSettings m_settings;
	CameraNavigationState m_navigation;
	RenderViewCameraData m_camera;
	std::optional<std::uint64_t> m_worldGeneration;
	const EngineRenderingSettingsState& m_defaults;
	const CVarControlExecutor& m_variables;
	std::string m_showError;
	ViewportRenderRequest m_renderRequest{.ViewportId = 1, .Generation = 1, .ViewKind = RenderViewKind::Scene, .Extent = {1280u, 720u}};
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	EditorExternalCaptureCommands m_externalCapture;
	EditorIconService m_captureIcon;
#endif
};
