// Arranges the rendering sections and filters them by the user's search.

#include "Settings/SettingsPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Settings/Rendering/RenderingSections.h"

#include <imgui.h>

#include <string_view>

struct RenderingSection final
{
	const char* Heading;
	std::string_view Keywords;
	void (*Draw)(ConsoleVariableControlRequest&);
};

void SettingsPanel::DrawRenderingSettings(ConsoleVariableControlRequest& edits) const
{
	static constexpr RenderingSection sections[] = {
		{"Display", "vsync high-performance adapter gpu", DrawDisplaySettings},
		{"Exposure", "exposure mode manual automatic metering histogram compensation ev luminance minimum maximum adaptation", ExposureSettingsEditor::DrawSettings},
		{"Tone Mapping", "tone mapper aces reinhard filmic", DrawToneMappingSettings},
		{"Upscaling", "provider linear dlss quality native aa balanced performance", DrawUpscalingSettings},
		{"Geometry", "gbuffer rasterized ray tracing mesh auto batching", DrawGeometrySettings},
		{"Lighting Denoising", "denoiser linear filtered copy dlss ray reconstruction", DrawLightingDenoisingSettings},
		{"Ray Tracing Scene", "tlas refit acceleration structure", DrawRayTracingSceneSettings},
	};

	bool bFoundSection = false;
	ImGui::PushID(m_sectionFilter.empty() ? "AllSettings" : "FilteredSettings");

	for (const RenderingSection& section : sections)
	{
		const bool bHeadingMatches = Strings::ContainsIgnoreCase(section.Heading, m_sectionFilter);
		const bool bSkipSection = !bHeadingMatches && !Strings::ContainsIgnoreCase(section.Keywords, m_sectionFilter);
		if (bSkipSection)
		{
			continue;
		}

		bFoundSection = true;
		constexpr ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth;
		const bool bNodeOpen = ImGui::TreeNodeEx(section.Heading, flags);
		if (bNodeOpen)
		{
			section.Draw(edits);
			ImGui::TreePop();
		}
	}

	ImGui::PopID();

	if (!bFoundSection)
	{
		ImGui::TextDisabled("No matching rendering settings.");
	}
}
