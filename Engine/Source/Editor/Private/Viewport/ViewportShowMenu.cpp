// Lets the user switch individual kinds of scene content and lighting on or off in the rendered image.

#include "Viewport/ViewportPanel.h"

#include "Icons/EditorGlyphs.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>

#include <cstdint>
#include <iterator>
#include <utility>

enum class ShowGroup : std::uint8_t
{
	Common,
	DirectionalLights,
	LocalLights,
	DirectLighting,
	IndirectLighting,
	Shadows
};

struct ShowControl final
{
	ShowGroup Group;
	const char* Label;
	const char* Name;
	const char* Glyph;
};

static constexpr ShowControl showControls[] = {
	{ShowGroup::Common, "Sky", "r.Scene.Sky.Enabled", EditorGlyphs::Sky},
	{ShowGroup::Common, "Static Meshes", "r.Scene.Meshes.Static", EditorGlyphs::StaticMesh},
	{ShowGroup::Common, "Skinned Meshes", "r.Scene.Meshes.Skinned", EditorGlyphs::SkinnedMesh},
	{ShowGroup::Common, "Emissive", "r.Scene.Materials.Emissive", EditorGlyphs::ViewEmissive},
	{ShowGroup::DirectionalLights, "Directional Lights", "r.Scene.Lights.Directional", EditorGlyphs::DirectionalLight},
	{ShowGroup::LocalLights, "Point Lights", "r.Scene.Lights.Point", EditorGlyphs::PointLight},
	{ShowGroup::LocalLights, "Spot Lights", "r.Scene.Lights.Spot", EditorGlyphs::SpotLight},
	{ShowGroup::LocalLights, "Rect Lights", "r.Scene.Lights.Rect", EditorGlyphs::RectLight},
	{ShowGroup::DirectLighting, "Diffuse", "r.Lighting.Direct.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{ShowGroup::DirectLighting, "Specular", "r.Lighting.Direct.Specular", EditorGlyphs::ViewDirectSpecular},
	{ShowGroup::DirectLighting, "Subsurface", "r.Lighting.Direct.Subsurface", EditorGlyphs::ViewDirectSubsurface},
	{ShowGroup::IndirectLighting, "Diffuse", "r.Lighting.Indirect.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{ShowGroup::IndirectLighting, "Specular", "r.Lighting.Indirect.Specular", EditorGlyphs::ViewDirectSpecular},
	{ShowGroup::Shadows, "Direct Shadows", "r.Lighting.Shadows.Direct", EditorGlyphs::ViewAmbientOcclusion},
	{ShowGroup::Shadows, "Indirect Shadows", "r.Lighting.Shadows.Indirect", EditorGlyphs::ViewAmbientOcclusion}};

static void DrawShowOptions(ShowGroup group, ConsoleVariableControlRequest& changes)
{
	for (const ShowControl& control : showControls)
	{
		const bool bGroupMatches = control.Group == group;
		if (bGroupMatches)
		{
			const std::string label = EditorGlyphs::Label(control.Glyph, control.Label);
			auto* const labelText = label.c_str();
			DrawConsoleVariableCheckbox(labelText, control.Name, changes);
		}
	}
}

static void DrawShowAll(ShowGroup group, ConsoleVariableControlRequest& changes)
{
	unsigned int enabledOptions = 0;
	unsigned int allOptions = 0;
	for (std::size_t index = 0; index < std::size(showControls); ++index)
	{
		const ShowControl& control = showControls[index];
		const unsigned int option = control.Group == group ? 1u << index : 0u;
		allOptions |= option;
		enabledOptions |= ReadConsoleVariableBool(control.Name) ? option : 0u;
	}

	const char* toggled = enabledOptions != 0 ? "false" : "true";
	const bool bFlagsChanged = ImGui::CheckboxFlags("All", &enabledOptions, allOptions);
	if (!bFlagsChanged)
	{
		return;
	}

	for (const ShowControl& control : showControls)
	{
		const bool bGroupMatches = control.Group == group;
		if (bGroupMatches)
		{
			changes.Entries.push_back({control.Name, toggled});
		}
	}
}

static void DrawShowSubmenu(const char* label, const char* glyph, ShowGroup group, ConsoleVariableControlRequest& changes)
{
	const std::string menuLabel = EditorGlyphs::Label(glyph, label);
	const bool bMenuOpen = ImGui::BeginMenu(menuLabel.c_str());
	if (bMenuOpen)
	{
		DrawShowAll(group, changes);
		ImGui::Separator();
		DrawShowOptions(group, changes);
		ImGui::EndMenu();
	}
}

static void DrawShowControls(const ConsoleVariableControlExecutor& variables, std::string& error)
{
	ConsoleVariableControlRequest changes{.Operation = ConsoleVariableControlOperation::Set};
	static const std::string defaultsLabel = EditorGlyphs::Label(EditorGlyphs::Reset, "Use Defaults");
	const bool bReset = ImGui::Button(defaultsLabel.c_str());
	ImGui::SeparatorText("Common Show Flags");
	DrawShowOptions(ShowGroup::Common, changes);
	ImGui::SeparatorText("Light Types");
	DrawShowOptions(ShowGroup::DirectionalLights, changes);
	DrawShowSubmenu("Local Lights", EditorGlyphs::PointLight, ShowGroup::LocalLights, changes);
	ImGui::SeparatorText("Lighting Components");
	DrawShowSubmenu("Direct Lighting", EditorGlyphs::DirectionalLight, ShowGroup::DirectLighting, changes);
	DrawShowSubmenu("Indirect Lighting", EditorGlyphs::Light, ShowGroup::IndirectLighting, changes);
	ImGui::SeparatorText("Lighting Features");
	DrawShowSubmenu("Shadows", EditorGlyphs::ViewAmbientOcclusion, ShowGroup::Shadows, changes);
	if (bReset)
	{
		changes.Entries.clear();
		for (const ShowControl& control : showControls)
		{
			changes.Entries.push_back({control.Name, "true"});
		}
	}

	const bool bEntriesEmpty = changes.Entries.empty();
	if (!bEntriesEmpty)
	{
		error = variables(std::move(changes)).Error;
	}

	const bool bErrorEmpty = error.empty();
	if (!bErrorEmpty)
	{
		ImGui::Separator();
		ImGui::TextWrapped("Show edit rejected: %s", error.c_str());
	}
}

void ViewportPanel::DrawShowMenu()
{
	static const std::string showLabel = EditorGlyphs::Label(EditorGlyphs::EyeVisible, "Show");
	const bool bButtonPressed = ImGui::Button(showLabel.c_str());
	if (bButtonPressed)
	{
		ImGui::OpenPopup("ViewportShowMenu");
	}

	ImGui::SetItemTooltip("Shared rendering controls for all viewports.");

	const bool bViewportShowMenuOpen = ImGui::BeginPopup("ViewportShowMenu");
	if (bViewportShowMenuOpen)
	{
		DrawShowControls(m_variables, m_showError);
		ImGui::EndPopup();
	}
}
