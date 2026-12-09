#pragma once

#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include <imgui.h>
#include <memory>
#include <optional>

class EditorIconService;
class ViewportOverlay;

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
	const ViewportRenderRequest& GetRenderRequest() const noexcept;

	std::uint64_t GetDisplayedGeneration() const noexcept { return m_presentation.Generation; }

	void SetOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept;
	std::optional<ViewportInputBounds> Draw(const ImVec2& position, const ImVec2& size, EditorIconService& icons, bool bDisableInteraction);

private:
	void BuildViewportImage();
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;
	bool DrawOverlay(EditorIconService& icons, bool bDisableInteraction) noexcept;

	ViewportRenderRequest m_renderRequest = {};
	ViewportPresentationSnapshot m_presentation = {};
	std::unique_ptr<ViewportOverlay> m_overlay;
};
