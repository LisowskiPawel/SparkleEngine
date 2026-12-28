// Lets the user choose what the viewport shows: the lit image or one of its diagnostic visualizations.

#include "Viewport/ViewportPanel.h"

#include "Icons/EditorGlyphs.h"

#include <imgui.h>

#include <algorithm>
#include <cstdint>
#include <string>

enum class ViewModeGroup : std::uint8_t
{
	Common,
	GBuffer,
	Lighting
};

struct ViewModePresentation final
{
	ViewModeGroup Group;
	RenderViewMode Mode;
	const char* Glyph;
	const char* Label;
};

static constexpr ViewModePresentation viewModes[] = {
	{ViewModeGroup::Common, RenderViewMode::Lit, EditorGlyphs::ViewLit, "Lit"},
	{ViewModeGroup::Common, RenderViewMode::Wireframe, EditorGlyphs::ViewMode, "Wireframe"},
	{ViewModeGroup::Common, RenderViewMode::GpuSceneInstances, EditorGlyphs::ViewMode, "GPU Scene Instances"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferDiffuse, EditorGlyphs::ViewDiffuse, "GBuffer Diffuse"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferWorldPixelNormal, EditorGlyphs::ViewWorldDirection, "GBuffer World Pixel Normal"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferWorldVertexNormal, EditorGlyphs::ViewWorldDirection, "GBuffer World Vertex Normal"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferWorldTangent, EditorGlyphs::ViewWorldDirection, "GBuffer World Tangent"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferRoughness, EditorGlyphs::ViewRoughness, "GBuffer Roughness"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferMetallic, EditorGlyphs::ViewMetallic, "GBuffer Metallic"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferEmissive, EditorGlyphs::ViewEmissive, "GBuffer Emissive"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferAmbientOcclusion, EditorGlyphs::ViewAmbientOcclusion, "GBuffer Ambient Occlusion"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferSubsurfaceColor, EditorGlyphs::ViewSubsurfaceColor, "GBuffer Subsurface Color"},
	{ViewModeGroup::GBuffer, RenderViewMode::GBufferSubsurfaceStrength, EditorGlyphs::ViewSubsurfaceStrength, "GBuffer Subsurface Strength"},
	{ViewModeGroup::Lighting, RenderViewMode::DirectDiffuse, EditorGlyphs::ViewDirectDiffuse, "Direct Diffuse"},
	{ViewModeGroup::Lighting, RenderViewMode::DirectSpecular, EditorGlyphs::ViewDirectSpecular, "Direct Specular"},
	{ViewModeGroup::Lighting, RenderViewMode::DirectSubsurface, EditorGlyphs::ViewDirectSubsurface, "Direct Subsurface"},
	{ViewModeGroup::Lighting, RenderViewMode::IndirectDiffuse, EditorGlyphs::ViewDirectDiffuse, "Indirect Diffuse"},
	{ViewModeGroup::Lighting, RenderViewMode::IndirectSpecular, EditorGlyphs::ViewDirectSpecular, "Indirect Specular"}};

static void DrawViewModeOptions(ViewModeGroup group, RenderViewMode& viewMode)
{
	for (const ViewModePresentation& option : viewModes)
	{
		const bool bGroupDiffers = option.Group != group;
		if (bGroupDiffers)
		{
			continue;
		}

		const bool bSelected = option.Mode == viewMode;
		const std::string optionLabel = EditorGlyphs::Label(option.Glyph, option.Label);
		const bool bMenuItem = ImGui::MenuItem(optionLabel.c_str(), nullptr, bSelected);
		if (bMenuItem)
		{
			viewMode = option.Mode;
		}

		if (bSelected)
		{
			ImGui::SetItemDefaultFocus();
		}
	}
}

static void DrawViewModeSubmenu(const char* label, ViewModeGroup group, RenderViewMode& viewMode)
{
	const std::string menuLabel = EditorGlyphs::Label(EditorGlyphs::ViewMode, label);
	const bool bMenuOpen = ImGui::BeginMenu(menuLabel.c_str());
	if (bMenuOpen)
	{
		DrawViewModeOptions(group, viewMode);
		ImGui::EndMenu();
	}
}

void ViewportPanel::DrawViewModeMenu(bool bCompact)
{
	RenderViewMode viewMode = m_renderRequest.ViewMode;
	const ViewModePresentation& current = *std::ranges::find(viewModes, viewMode, &ViewModePresentation::Mode);
	const std::string preview = EditorGlyphs::Label(current.Glyph, current.Label);
	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	const float maxWidth = (bCompact ? 145.0f : 260.0f) * dpiScale;
	const float padding = ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2.0f;
	const float previewWidth = ImGui::CalcTextSize(preview.c_str()).x + padding;

	const float previewItemWidth = std::clamp(previewWidth, 100.0f * dpiScale, maxWidth);
	ImGui::SetNextItemWidth(previewItemWidth);
	const bool bComboOpen = ImGui::BeginCombo("##ViewportViewMode", preview.c_str());
	if (bComboOpen)
	{
		DrawViewModeOptions(ViewModeGroup::Common, viewMode);
		ImGui::SeparatorText("Visualizations");
		DrawViewModeSubmenu("GBuffer", ViewModeGroup::GBuffer, viewMode);
		DrawViewModeSubmenu("Lighting", ViewModeGroup::Lighting, viewMode);
		ImGui::EndCombo();
	}

	const bool bViewModeDiffers = m_renderRequest.ViewMode != viewMode;
	if (bViewModeDiffers)
	{
		m_renderRequest.ViewMode = viewMode;
		++m_renderRequest.Generation;
	}
}
