#include "Viewport/ViewportPanel.h"
#include "Viewport/ViewportToolbar.h"

#include "Workspace/EditorWorkspaceLayout.h"
#include "Editor/Public/Viewport/ViewportOverlay.h"

#include <algorithm>
#include <utility>

#include <imgui.h>

ViewportPanel::ViewportPanel() noexcept = default;

ViewportPanel::~ViewportPanel() noexcept = default;

void ViewportPanel::SetViewMode(RenderViewMode viewMode) noexcept
{
	if (viewMode < RenderViewMode::Count && m_renderRequest.ViewMode != viewMode)
	{
		m_renderRequest.ViewMode = viewMode;
		++m_renderRequest.Generation;
	}
}

void ViewportPanel::SetPresentation(const ViewportPresentationSnapshot& presentation) noexcept
{
	m_presentation = presentation;
}

void ViewportPanel::SetExposureOverrides(const ViewportExposureOverrides& overrides) noexcept
{
	if (!(m_renderRequest.Exposure == overrides))
	{
		m_renderRequest.Exposure = overrides;
		++m_renderRequest.Generation;
	}
}

void ViewportPanel::UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept
{
	const float clampedWidth = (std::max)(EditorWorkspaceLayout::MinimumViewportExtent, availableWidth);
	const float clampedHeight = (std::max)(EditorWorkspaceLayout::MinimumViewportExtent, availableHeight);
	const RenderViewportExtent extent{static_cast<std::uint32_t>(clampedWidth), static_cast<std::uint32_t>(clampedHeight)};
	if (m_renderRequest.Extent != extent)
	{
		m_renderRequest.Extent = extent;
		++m_renderRequest.Generation;
	}
}

void ViewportPanel::SetOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept
{
	m_overlay = std::move(overlay);
}

bool ViewportPanel::DrawOverlay(EditorIconService& icons, float top, bool bDisableInteraction) noexcept
{
	if (!m_overlay)
	{
		return false;
	}
	const float margin = ImGui::GetFontSize() * 0.75f;
	const ImVec2 origin = ImGui::GetWindowPos();
	const float width = m_overlay->MeasureWidth();
	const float rightAlignedOffset = ImGui::GetWindowWidth() - width - margin;
	const float horizontalOffset = (std::max)(margin, rightAlignedOffset);
	const ImVec2 overlayPosition(origin.x + horizontalOffset, top + margin);
	ImGui::SetCursorScreenPos(overlayPosition);
	m_overlay->Draw(icons, bDisableInteraction);
	return ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
}

void ViewportPanel::DrawToolbar(ViewportToolbar& toolbar, float width, std::string_view levelName, bool bDisableInteraction)
{
	const float toolbarHeight = ImGui::GetFrameHeightWithSpacing();
	constexpr auto toolbarFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
	if (ImGui::BeginChild("Viewport Tools", ImVec2(0.0f, toolbarHeight), ImGuiChildFlags_None, toolbarFlags))
	{
		const auto mode = toolbar.Draw(width, levelName, m_renderRequest.ViewMode, bDisableInteraction);
		if (mode)
		{
			SetViewMode(*mode);
		}
	}
	ImGui::EndChild();
}

std::optional<ViewportInputBounds> ViewportPanel::DrawViewportSurface(EditorIconService& icons, bool bDisableInteraction)
{
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 surface = ImGui::GetContentRegionAvail();
	UpdateRequestedExtent(surface.x, surface.y);

	ImGui::BeginDisabled(bDisableInteraction);
	BuildViewportImage(origin, surface);
	const bool bOverlayHovered = DrawOverlay(icons, origin.y, bDisableInteraction);
	ImGui::EndDisabled();
	const bool bDrawable = surface.x > 0.0f && surface.y > 0.0f;
	if (!bDrawable || bOverlayHovered)
	{
		return std::nullopt;
	}
	return ViewportInputBounds{.Left = origin.x, .Top = origin.y, .Right = origin.x + surface.x, .Bottom = origin.y + surface.y};
}

std::optional<ViewportInputBounds> ViewportPanel::Draw(
	const ImVec2& position,
	const ImVec2& size,
	ViewportToolbar& toolbar,
	EditorIconService& icons,
	std::string_view levelName,
	bool bDisableInteraction)
{
	ImGui::SetNextWindowPos(position);
	ImGui::SetNextWindowSize(size);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;

	std::optional<ViewportInputBounds> bounds;
	if (ImGui::Begin("Viewport", nullptr, flags))
	{
		DrawToolbar(toolbar, size.x, levelName, bDisableInteraction);
		bounds = DrawViewportSurface(icons, bDisableInteraction);
	}
	ImGui::End();
	ImGui::PopStyleVar();
	return bounds;
}

void ViewportPanel::BuildViewportImage(ImVec2 origin, ImVec2 available)
{
	if (!m_presentation.Texture || !m_presentation.Extent.IsValid())
	{
		ImGui::TextDisabled("Waiting for viewport output.");
		return;
	}

	const float imageWidth = static_cast<float>(m_presentation.Extent.Width);
	const float imageHeight = static_cast<float>(m_presentation.Extent.Height);
	const float scale = (std::min)(available.x / imageWidth, available.y / imageHeight);
	if (scale > 0.0f)
	{
		const ImVec2 size(imageWidth * scale, imageHeight * scale);
		const ImVec2 topLeft(origin.x + (available.x - size.x) * 0.5f, origin.y + (available.y - size.y) * 0.5f);
		ImGui::SetCursorScreenPos(topLeft);
		ImGui::Image(static_cast<ImTextureID>(m_presentation.Texture.Pack()), size);
	}
}
