#pragma once

#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include <imgui.h>
#include <memory>
#include <optional>
#include <string_view>

class EditorIconService;
class ViewportOverlay;
class ViewportToolbar;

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
	ViewportPanel() noexcept;
	~ViewportPanel() noexcept;

	ViewportPanel(const ViewportPanel&) = delete;
	ViewportPanel(ViewportPanel&&) = delete;
	ViewportPanel& operator=(const ViewportPanel&) = delete;
	ViewportPanel& operator=(ViewportPanel&&) = delete;

	void SetViewMode(RenderViewMode viewMode) noexcept;
	void SetExposureOverrides(const ViewportExposureOverrides& overrides) noexcept;
	void SetPresentation(const ViewportPresentationSnapshot& presentation) noexcept;

	const ViewportRenderRequest& GetRenderRequest() const noexcept { return m_renderRequest; }

	std::uint64_t GetDisplayedGeneration() const noexcept { return m_presentation.Generation; }

	void SetOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept;
	std::optional<ViewportInputBounds> Draw(const ImVec2& position, const ImVec2& size, ViewportToolbar& toolbar, EditorIconService& icons, std::string_view levelName, bool bDisableInteraction);

private:
	void DrawToolbar(ViewportToolbar& toolbar, float width, std::string_view levelName, bool bDisableInteraction);
	std::optional<ViewportInputBounds> DrawViewportSurface(EditorIconService& icons, bool bDisableInteraction);
	void BuildViewportImage(ImVec2 origin, ImVec2 available);
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;
	bool DrawOverlay(EditorIconService& icons, float top, bool bDisableInteraction) noexcept;

	ViewportRenderRequest m_renderRequest{
		.ViewportId = 1,
		.Generation = 1,
		.ViewKind = RenderViewKind::Scene,
		.Extent = {1280u, 720u},
		.RequestedOutputs = RenderOutputFlags::FinalColorLdr | RenderOutputFlags::SceneDepth
	};
	ViewportPresentationSnapshot m_presentation = {};
	std::unique_ptr<ViewportOverlay> m_overlay;
};
