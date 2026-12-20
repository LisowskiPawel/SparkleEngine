#include "Viewport/ViewportViewModeMenu.h"

#include "Renderer/Public/Viewport/RenderViewMode.h"
#include "Icons/EditorGlyphs.h"

#include <imgui.h>

#include <algorithm>
#include <span>
#include <string>

struct ViewModePresentation final
{
	RenderViewMode Mode;
	const char* Glyph;
	const char* Label;
};

static constexpr ViewModePresentation commonViewModes[] = {
	{RenderViewMode::Lit, EditorGlyphs::ViewLit, "Lit"},
	{RenderViewMode::Wireframe, EditorGlyphs::ViewMode, "Wireframe"},
	{RenderViewMode::GpuSceneInstances, EditorGlyphs::ViewMode, "GPU Scene Instances"},
};

static constexpr ViewModePresentation gbufferViewModes[] = {
	{RenderViewMode::GBufferDiffuse, EditorGlyphs::ViewDiffuse, "GBuffer Diffuse"},
	{RenderViewMode::GBufferWorldNormal, EditorGlyphs::ViewNormal, "GBuffer World Normal"},
	{RenderViewMode::GBufferWorldTangent, EditorGlyphs::ViewNormal, "GBuffer World Tangent"},
	{RenderViewMode::GBufferRoughness, EditorGlyphs::ViewRoughness, "GBuffer Roughness"},
	{RenderViewMode::GBufferMetallic, EditorGlyphs::ViewMetallic, "GBuffer Metallic"},
	{RenderViewMode::GBufferEmissive, EditorGlyphs::ViewEmissive, "GBuffer Emissive"},
	{RenderViewMode::GBufferAmbientOcclusion, EditorGlyphs::ViewAmbientOcclusion, "GBuffer Ambient Occlusion"},
	{RenderViewMode::GBufferSubsurfaceColor, EditorGlyphs::ViewSubsurfaceColor, "GBuffer Subsurface Color"},
	{RenderViewMode::GBufferSubsurfaceStrength, EditorGlyphs::ViewSubsurfaceStrength, "GBuffer Subsurface Strength"},
};

static constexpr ViewModePresentation lightingViewModes[] = {
	{RenderViewMode::DirectDiffuse, EditorGlyphs::ViewDirectDiffuse, "Direct Diffuse"},
	{RenderViewMode::DirectSpecular, EditorGlyphs::ViewDirectSpecular, "Direct Specular"},
	{RenderViewMode::DirectSubsurface, EditorGlyphs::ViewDirectSubsurface, "Direct Subsurface"},
	{RenderViewMode::IndirectDiffuse, EditorGlyphs::ViewDirectDiffuse, "Indirect Diffuse"},
	{RenderViewMode::IndirectSpecular, EditorGlyphs::ViewDirectSpecular, "Indirect Specular"},
};

struct ViewModeGroup final
{
	const char* Label;
	std::span<const ViewModePresentation> Modes;
};

static constexpr ViewModeGroup viewModeGroups[] = {{nullptr, commonViewModes}, {"GBuffer", gbufferViewModes}, {"Lighting", lightingViewModes}};

static const ViewModePresentation& DescribeViewMode(RenderViewMode viewMode) noexcept
{
	for (const ViewModeGroup& group : viewModeGroups)
	{
		const auto option = std::ranges::find(group.Modes, viewMode, &ViewModePresentation::Mode);
		if (option != group.Modes.end())
		{
			return *option;
		}
	}
	return commonViewModes[0];
}

static void DrawViewModeOptions(std::span<const ViewModePresentation> options, RenderViewMode active, std::optional<RenderViewMode>& selection)
{
	for (const ViewModePresentation& option : options)
	{
		const std::string label = EditorGlyphs::Label(option.Glyph, option.Label);
		const bool bSelected = option.Mode == active;
		if (ImGui::MenuItem(label.c_str(), nullptr, bSelected))
		{
			selection = option.Mode;
		}
		if (bSelected)
		{
			ImGui::SetItemDefaultFocus();
		}
	}
}

std::optional<RenderViewMode> DrawViewportViewModeMenu(RenderViewMode currentViewMode, bool bDisableInteraction, bool bCompact)
{
	std::optional<RenderViewMode> selection;
	const ViewModePresentation& current = DescribeViewMode(currentViewMode);
	const std::string preview = EditorGlyphs::Label(current.Glyph, current.Label);
	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	const float maxWidth = (bCompact ? 145.0f : 260.0f) * dpiScale;
	const float padding = ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2.0f;
	const float previewWidth = ImGui::CalcTextSize(preview.c_str()).x + padding;

	ImGui::BeginDisabled(bDisableInteraction);
	ImGui::SetNextItemWidth(std::clamp(previewWidth, 100.0f * dpiScale, maxWidth));
	if (ImGui::BeginCombo("##ViewportViewMode", preview.c_str()))
	{
		for (const ViewModeGroup& group : viewModeGroups)
		{
			if (!group.Label)
			{
				DrawViewModeOptions(group.Modes, currentViewMode, selection);
				ImGui::SeparatorText("Visualizations");
				continue;
			}
			const std::string label = EditorGlyphs::Label(EditorGlyphs::ViewMode, group.Label);
			if (ImGui::BeginMenu(label.c_str()))
			{
				DrawViewModeOptions(group.Modes, currentViewMode, selection);
				ImGui::EndMenu();
			}
		}
		ImGui::EndCombo();
	}
	ImGui::EndDisabled();
	return selection;
}
