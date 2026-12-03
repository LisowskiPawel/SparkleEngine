#pragma once

#include "Viewport/ViewportOutputAction.h"
#include "../../../Renderer/Public/Viewport/ViewportContracts.h"
#include "../../../Renderer/Public/UI/UiTextureHandle.h"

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
	void SetRenderProducts(const ViewportRenderProducts& renderProducts) noexcept;
	void SetFinalColorTexture(UiTextureHandle texture) noexcept;
	const ViewportRenderRequest& GetRenderRequest() const noexcept;

	std::uint64_t GetDisplayedGeneration() const noexcept { return m_renderProducts.GetGeneration(); }

	void RequestOutputAction(ViewportOutputAction action) noexcept;

	ViewportOutputAction ConsumeOutputAction() noexcept;

	void SetOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept;
	std::optional<ViewportInputBounds> Draw(const ImVec2& position, const ImVec2& size, EditorIconService& icons, bool bDisableInteraction);

private:
	void BuildViewportImage();
	void UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept;
	void BuildProgressOverlay() noexcept;
	bool DrawOverlay(EditorIconService& icons, bool bDisableInteraction) noexcept;

	ViewportRenderRequest m_renderRequest = {};
	ViewportRenderProducts m_renderProducts = {};
	UiTextureHandle m_finalColorTexture;
	ViewportOutputAction m_outputAction = ViewportOutputAction::None;
	std::unique_ptr<ViewportOverlay> m_overlay;
};
