#include "Viewport/ViewportViewModeMenu.h"

#include "Renderer/Public/Viewport/RenderViewMode.h"
#include "Icons/EditorIcon.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>

struct ViewModePresentation final
{
	RenderViewMode Mode;
	EditorIcons::EditorIcon Icon;
	const char* Label;
	const char* Category;
};

static constexpr auto viewModePresentations = std::to_array<ViewModePresentation>(
	{
		{RenderViewMode::Lit, EditorIcons::EditorIcon::ViewLit, "Lit", ""},
		{RenderViewMode::Wireframe, EditorIcons::EditorIcon::ViewMode, "Wireframe", ""},
		{RenderViewMode::GpuSceneInstances, EditorIcons::EditorIcon::ViewMode, "GPU Scene Instances", ""},
		{RenderViewMode::GBufferDiffuse, EditorIcons::EditorIcon::ViewDiffuse, "GBuffer Diffuse", "GBuffer"},
		{RenderViewMode::GBufferWorldNormal, EditorIcons::EditorIcon::ViewNormal, "GBuffer World Normal", "GBuffer"},
		{RenderViewMode::GBufferWorldTangent, EditorIcons::EditorIcon::ViewNormal, "GBuffer World Tangent", "GBuffer"},
		{RenderViewMode::GBufferRoughness, EditorIcons::EditorIcon::ViewRoughness, "GBuffer Roughness", "GBuffer"},
		{RenderViewMode::GBufferMetallic, EditorIcons::EditorIcon::ViewMetallic, "GBuffer Metallic", "GBuffer"},
		{RenderViewMode::GBufferEmissive, EditorIcons::EditorIcon::ViewEmissive, "GBuffer Emissive", "GBuffer"},
		{RenderViewMode::GBufferAmbientOcclusion, EditorIcons::EditorIcon::ViewAmbientOcclusion, "GBuffer Ambient Occlusion", "GBuffer"},
		{RenderViewMode::GBufferSubsurfaceColor, EditorIcons::EditorIcon::ViewSubsurfaceColor, "GBuffer Subsurface Color", "GBuffer"},
		{RenderViewMode::GBufferSubsurfaceStrength, EditorIcons::EditorIcon::ViewSubsurfaceStrength, "GBuffer Subsurface Strength", "GBuffer"},
		{RenderViewMode::DirectDiffuse, EditorIcons::EditorIcon::ViewDirectDiffuse, "Direct Diffuse", "Lighting"},
		{RenderViewMode::DirectSpecular, EditorIcons::EditorIcon::ViewDirectSpecular, "Direct Specular", "Lighting"},
		{RenderViewMode::DirectSubsurface, EditorIcons::EditorIcon::ViewDirectSubsurface, "Direct Subsurface", "Lighting"},
		{RenderViewMode::IndirectDiffuse, EditorIcons::EditorIcon::ViewDirectDiffuse, "Indirect Diffuse", "Lighting"},
		{RenderViewMode::IndirectSpecular, EditorIcons::EditorIcon::ViewDirectSpecular, "Indirect Specular", "Lighting"}
	});

static const ViewModePresentation& DescribeViewMode(RenderViewMode viewMode) noexcept
{
	const auto found = std::ranges::find(viewModePresentations, viewMode, &ViewModePresentation::Mode);
	return found != viewModePresentations.end() ? *found : viewModePresentations.front();
}

std::optional<RenderViewMode> DrawViewportViewModeMenu(RenderViewMode currentViewMode, bool bDisableInteraction, bool bCompact)
{
	std::optional<RenderViewMode> selection;

	ImGui::BeginDisabled(bDisableInteraction);
	const ViewModePresentation& currentPresentation = DescribeViewMode(currentViewMode);
	const std::string previewLabel = EditorIcons::MakeIconLabel(currentPresentation.Icon, currentPresentation.Label);
	ImGui::SetNextItemWidth(bCompact ? 145.0f : 220.0f);
	if (ImGui::BeginCombo("##ViewportViewMode", previewLabel.c_str()))
	{
		std::string_view category;
		for (const ViewModePresentation& option : viewModePresentations)
		{
			if (option.Category != category)
			{
				category = option.Category;
				ImGui::SeparatorText(option.Category);
			}
			const std::string label = EditorIcons::MakeIconLabel(option.Icon, option.Label);
			const bool bSelected = option.Mode == currentViewMode;
			if (ImGui::Selectable(label.c_str(), bSelected))
			{
				selection = option.Mode;
			}
			if (bSelected)
			{
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}
	ImGui::EndDisabled();
	return selection;
}
