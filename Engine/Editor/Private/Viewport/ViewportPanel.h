#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "Editor/Public/ExternalCapture/EditorExternalCaptureCommands.h"
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
#include "Icons/EditorIconService.h"
#endif

#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>

class EditorViewportSettings;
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
	ViewportPanel(EditorViewportSettings& settings, const EngineRenderingSettingsState& defaults, const CVarControlExecutor& variables, EditorExternalCaptureCommands capture) noexcept;

	ViewportPanel(const ViewportPanel&) = delete;
	ViewportPanel& operator=(const ViewportPanel&) = delete;

	void SetViewMode(RenderViewMode viewMode) noexcept;
	void SetExposureOverrides(const ViewportExposureOverrides& overrides) noexcept;

	void SetPresentation(const ViewportPresentationSnapshot& presentation) noexcept { m_presentation = presentation; }

	const ViewportRenderRequest& GetRenderRequest() const noexcept { return m_renderRequest; }

	std::uint64_t GetDisplayedGeneration() const noexcept { return m_presentation.Generation; }

	std::optional<ViewportInputBounds> Draw(const ImVec2& position, const ImVec2& size, std::string_view levelName, bool bDisableInteraction);

private:
	void DrawToolbar(float width, std::string_view levelName, bool bDisableInteraction);
	std::optional<ViewportInputBounds> DrawViewportSurface(bool bDisableInteraction);
	void BuildViewportImage(ImVec2 origin, ImVec2 available);
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;

	EditorViewportSettings& m_settings;
	const EngineRenderingSettingsState& m_defaults;
	const CVarControlExecutor& m_variables;
	std::string m_showError;
	ViewportRenderRequest m_renderRequest{
		.ViewportId = 1,
		.Generation = 1,
		.ViewKind = RenderViewKind::Scene,
		.Extent = {1280u, 720u},
		.RequestedOutputs = RenderOutputFlags::FinalColorLdr | RenderOutputFlags::SceneDepth
	};
	ViewportPresentationSnapshot m_presentation = {};
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	EditorExternalCaptureCommands m_externalCapture;
	EditorIconService m_captureIcon;
	#endif
};
