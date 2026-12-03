#include "PCH.h"
#include "Viewport/ViewportPanel.h"

#include "Viewport/ReferencePathTracer/ReferencePathTracerOverlay.h"
#include "Workspace/EditorWorkspaceLayout.h"

#include "Editor/Public/Viewport/ViewportOverlay.h"

#include <algorithm>
#include <utility>

#include <imgui.h>

static ImVec2 ComputeViewportImageSize(const ImVec2& availableRegion, const RenderViewportExtent& extent) noexcept
{
	if (!extent.IsValid() || availableRegion.x <= 0.0f || availableRegion.y <= 0.0f)
	{
		return ImVec2(0.0f, 0.0f);
	}

	const float extentWidth = static_cast<float>(extent.Width);
	const float extentHeight = static_cast<float>(extent.Height);
	const float scale = (std::min) (availableRegion.x / extentWidth, availableRegion.y / extentHeight);
	return ImVec2(extentWidth * scale, extentHeight * scale);
}

ViewportPanel::ViewportPanel() noexcept
{
	m_renderRequest.ViewportId = 1;
	m_renderRequest.Generation = 1;
	m_renderRequest.ViewKind = RenderViewKind::Scene;
	m_renderRequest.RequestedOutputs = RenderOutputFlags::FinalColorLdr | RenderOutputFlags::SceneDepth;
	m_renderRequest.Extent = RenderViewportExtent{1280u, 720u};
}

ViewportPanel::~ViewportPanel() noexcept = default;

void ViewportPanel::RequestOutputAction(ViewportOutputAction action) noexcept
{
	m_outputAction = action;
}

void ViewportPanel::SetViewMode(RenderViewMode viewMode) noexcept
{
	if (viewMode < RenderViewMode::Count && m_renderRequest.ViewMode != viewMode)
	{
		m_renderRequest.ViewMode = viewMode;
		++m_renderRequest.Generation;
	}
}

void ViewportPanel::SetRenderProducts(const ViewportRenderProducts& renderProducts) noexcept
{
	m_renderProducts = renderProducts;
}

void ViewportPanel::SetFinalColorTexture(UiTextureHandle texture) noexcept
{
	m_finalColorTexture = texture;
}

void ViewportPanel::SetExposureOverrides(const ViewportExposureOverrides& overrides) noexcept
{
	if (!(m_renderRequest.Exposure == overrides))
	{
		m_renderRequest.Exposure = overrides;
		++m_renderRequest.Generation;
	}
}

const ViewportRenderRequest& ViewportPanel::GetRenderRequest() const noexcept
{
	return m_renderRequest;
}

ViewportOutputAction ViewportPanel::ConsumeOutputAction() noexcept
{
	return std::exchange(m_outputAction, ViewportOutputAction::None);
}

void ViewportPanel::UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept
{
	const float clampedWidth = (std::max) (EditorWorkspaceLayout::MinimumViewportExtent, availableWidth);
	const float clampedHeight = (std::max) (EditorWorkspaceLayout::MinimumViewportExtent, availableHeight);
	const RenderViewportExtent extent{static_cast<std::uint32_t>(clampedWidth), static_cast<std::uint32_t>(clampedHeight)};
	if (extent.IsValid() && m_renderRequest.Extent != extent)
	{
		m_renderRequest.Extent = extent;
		++m_renderRequest.Generation;
	}
}

void ViewportPanel::BuildProgressOverlay() noexcept
{
	const ViewportRenderProgress& progress = m_renderProducts.GetProgress();
	if (m_renderRequest.ViewMode != RenderViewMode::ReferencePathTracer || progress.State == ViewportRenderProgressState::None)
	{
		return;
	}

	const ImVec2 viewportMin = ImGui::GetWindowPos();
	ImGui::SetCursorScreenPos(ImVec2(viewportMin.x + 12.0f, viewportMin.y + 12.0f));
	const auto actions = DrawReferencePathTracerOverlay(progress);
	if (actions.ViewMode)
	{
		SetViewMode(*actions.ViewMode);
	}
	if (actions.RenderAction != ViewportRenderAction::None)
	{
		m_renderRequest.RenderAction = actions.RenderAction;
		++m_renderRequest.RenderActionSequence;
		++m_renderRequest.Generation;
	}
	if (actions.OutputAction != ViewportOutputAction::None)
	{
		RequestOutputAction(actions.OutputAction);
	}
}

void ViewportPanel::SetOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept
{
	m_overlay = std::move(overlay);
}

bool ViewportPanel::DrawOverlay(EditorIconService& icons, bool bDisableInteraction) noexcept
{
	if (!m_overlay)
	{
		return false;
	}
	const float margin = ImGui::GetFontSize() * 0.75f;
	const ImVec2 origin = ImGui::GetWindowPos();
	const float width = m_overlay->MeasureWidth();
	const float rightAlignedOffset = ImGui::GetWindowWidth() - width - margin;
	const float horizontalOffset = (std::max) (margin, rightAlignedOffset);
	const ImVec2 overlayPosition(origin.x + horizontalOffset, origin.y + margin);
	ImGui::SetCursorScreenPos(overlayPosition);
	m_overlay->Draw(icons, bDisableInteraction);
	return ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
}

static void BeginViewportWindow(const ImVec2& position, const ImVec2& size)
{
	ImGui::SetNextWindowPos(position, ImGuiCond_Always);
	ImGui::SetNextWindowSize(size, ImGuiCond_Always);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);
	ImGui::PopStyleVar();
}

std::optional<ViewportInputBounds> ViewportPanel::Draw(const ImVec2& position, const ImVec2& size, EditorIconService& icons, bool bDisableInteraction)
{
	BeginViewportWindow(position, size);
	ImGui::BeginDisabled(bDisableInteraction);
	const float surfaceRegionHeight = (std::max) (EditorWorkspaceLayout::MinimumViewportExtent, ImGui::GetContentRegionAvail().y);
	ImGui::BeginChild("##ViewportSurface", ImVec2(0.0f, surfaceRegionHeight), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	const ImVec2 origin = ImGui::GetWindowPos();
	const ImVec2 surface = ImGui::GetWindowSize();
	BuildViewportImage();
	BuildProgressOverlay();
	const bool bOverlayHovered = DrawOverlay(icons, bDisableInteraction);
	ImGui::EndChild();
	ImGui::EndDisabled();
	ImGui::End();
	if (bOverlayHovered || surface.x <= 0.0f || surface.y <= 0.0f)
	{
		return std::nullopt;
	}
	return ViewportInputBounds{.Left = origin.x, .Top = origin.y, .Right = origin.x + surface.x, .Bottom = origin.y + surface.y};
}

void ViewportPanel::BuildViewportImage()
{
	const ImVec2 availableRegion = ImGui::GetContentRegionAvail();
	UpdateRequestedExtent(availableRegion.x, availableRegion.y);

	const RenderProduct* finalColor = m_renderProducts.FindProduct(RenderOutputFlags::FinalColorLdr);
	if (!m_finalColorTexture || finalColor == nullptr)
	{
		ImGui::TextDisabled("Waiting for viewport output.");
	}
	else
	{
		const ImVec2 imageSize = ComputeViewportImageSize(availableRegion, finalColor->Extent);
		const ImVec2 start = ImGui::GetCursorPos();
		if (availableRegion.x > imageSize.x)
		{
			ImGui::SetCursorPosX(start.x + ((availableRegion.x - imageSize.x) * 0.5f));
		}
		if (availableRegion.y > imageSize.y)
		{
			ImGui::SetCursorPosY(start.y + ((availableRegion.y - imageSize.y) * 0.5f));
		}

		ImGui::Image(static_cast<ImTextureID>(m_finalColorTexture.Pack()), imageSize);
	}
}
