#include "Viewport/ViewportShowMenu.h"

#include "Icons/EditorGlyphs.h"

#include <imgui.h>

#include <cstdint>
#include <span>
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
	{ShowGroup::Common, "Sky", "r.Sky.Enabled", EditorGlyphs::Sky},
	{ShowGroup::Common, "Static Meshes", "r.Meshes.Static", EditorGlyphs::StaticMesh},
	{ShowGroup::Common, "Skinned Meshes", "r.Meshes.Skinned", EditorGlyphs::SkinnedMesh},
	{ShowGroup::Common, "Emissive", "r.Lighting.Emissive", EditorGlyphs::ViewEmissive},
	{ShowGroup::DirectionalLights, "Directional Lights", "r.Lighting.Lights.Directional", EditorGlyphs::DirectionalLight},
	{ShowGroup::LocalLights, "Point Lights", "r.Lighting.Lights.Point", EditorGlyphs::PointLight},
	{ShowGroup::LocalLights, "Spot Lights", "r.Lighting.Lights.Spot", EditorGlyphs::SpotLight},
	{ShowGroup::LocalLights, "Rect Lights", "r.Lighting.Lights.Rect", EditorGlyphs::RectLight},
	{ShowGroup::DirectLighting, "Diffuse", "r.Lighting.Direct.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{ShowGroup::DirectLighting, "Specular", "r.Lighting.Direct.Specular", EditorGlyphs::ViewDirectSpecular},
	{ShowGroup::DirectLighting, "Subsurface", "r.Lighting.Direct.Subsurface", EditorGlyphs::ViewDirectSubsurface},
	{ShowGroup::IndirectLighting, "Diffuse", "r.Lighting.Indirect.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{ShowGroup::IndirectLighting, "Specular", "r.Lighting.Indirect.Specular", EditorGlyphs::ViewDirectSpecular},
	{ShowGroup::Shadows, "Direct Shadows", "r.Lighting.Shadows.Direct", EditorGlyphs::ViewAmbientOcclusion},
	{ShowGroup::Shadows, "Indirect Shadows", "r.Lighting.Shadows.Indirect", EditorGlyphs::ViewAmbientOcclusion}
};

struct ShowMenuGroup final
{
	ShowGroup Group;
	const char* Section;
	const char* Submenu;
	const char* Glyph;
};

static constexpr ShowMenuGroup showGroups[] = {
	{ShowGroup::Common, "Common Show Flags", nullptr, nullptr},
	{ShowGroup::DirectionalLights, "Light Types", nullptr, nullptr},
	{ShowGroup::LocalLights, nullptr, "Local Lights", EditorGlyphs::PointLight},
	{ShowGroup::DirectLighting, "Lighting Components", "Direct Lighting", EditorGlyphs::DirectionalLight},
	{ShowGroup::IndirectLighting, nullptr, "Indirect Lighting", EditorGlyphs::Light},
	{ShowGroup::Shadows, "Lighting Features", "Shadows", EditorGlyphs::ViewAmbientOcclusion}
};

static CVarControlResult QueryShowControls(const CVarControlExecutor& executor)
{
	CVarControlRequest query{.Operation = CVarControlOperation::Query};
	for (const ShowControl& control : showControls)
	{
		query.Entries.push_back({control.Name, {}});
	}
	return executor(std::move(query));
}

static void DrawShowOptions(ShowGroup group, std::span<const CVarControlValue> values, CVarControlRequest& changes)
{
	for (std::size_t index = 0; index < values.size(); ++index)
	{
		const ShowControl& control = showControls[index];
		bool bEnabled = values[index].Value == "true";
		if (control.Group == group && ImGui::Checkbox(EditorGlyphs::Label(control.Glyph, control.Label).c_str(), &bEnabled))
		{
			changes.Entries.push_back({control.Name, bEnabled ? "true" : "false"});
		}
	}
}

static void DrawShowAll(ShowGroup group, std::span<const CVarControlValue> values, CVarControlRequest& changes)
{
	unsigned int enabledOptions = 0;
	unsigned int allOptions = 0;
	for (std::size_t index = 0; index < values.size(); ++index)
	{
		const unsigned int option = showControls[index].Group == group ? 1u << index : 0u;
		allOptions |= option;
		enabledOptions |= values[index].Value == "true" ? option : 0u;
	}
	const char* toggled = enabledOptions != 0 ? "false" : "true";
	if (!ImGui::CheckboxFlags("All", &enabledOptions, allOptions))
	{
		return;
	}
	for (const ShowControl& control : showControls)
	{
		if (control.Group == group)
		{
			changes.Entries.push_back({control.Name, toggled});
		}
	}
}

static void DrawShowGroup(const ShowMenuGroup& group, std::span<const CVarControlValue> values, CVarControlRequest& changes)
{
	if (group.Section)
	{
		ImGui::SeparatorText(group.Section);
	}
	if (!group.Submenu)
	{
		DrawShowOptions(group.Group, values, changes);
	}
	else if (ImGui::BeginMenu(EditorGlyphs::Label(group.Glyph, group.Submenu).c_str()))
	{
		DrawShowAll(group.Group, values, changes);
		ImGui::Separator();
		DrawShowOptions(group.Group, values, changes);
		ImGui::EndMenu();
	}
}

static void DrawShowControls(const CVarControlExecutor& executor, std::string& error)
{
	const CVarControlResult response = QueryShowControls(executor);
	if (!response.Error.empty())
	{
		ImGui::TextWrapped("Show controls unavailable: %s", response.Error.c_str());
		return;
	}

	CVarControlRequest changes{.Operation = CVarControlOperation::Set};
	const bool bReset = ImGui::Button(EditorGlyphs::Label(EditorGlyphs::Reset, "Use Defaults").c_str());
	for (const ShowMenuGroup& group : showGroups)
	{
		DrawShowGroup(group, response.Values, changes);
	}
	if (bReset)
	{
		changes.Entries.clear();
		for (const ShowControl& control : showControls)
		{
			changes.Entries.push_back({control.Name, "true"});
		}
	}
	if (!changes.Entries.empty())
	{
		error = executor(std::move(changes)).Error;
	}
	if (!error.empty())
	{
		ImGui::Separator();
		ImGui::TextWrapped("Show edit rejected: %s", error.c_str());
	}
}

void DrawViewportShowMenu(const CVarControlExecutor& executor, bool bDisableInteraction, std::string& error)
{
	ImGui::BeginDisabled(bDisableInteraction);
	if (ImGui::Button(EditorGlyphs::Label(EditorGlyphs::EyeVisible, "Show").c_str()))
	{
		ImGui::OpenPopup("ViewportShowMenu");
	}
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Shared rendering controls for all viewports.");

	if (ImGui::BeginPopup("ViewportShowMenu"))
	{
		if (bDisableInteraction)
		{
			ImGui::CloseCurrentPopup();
		}
		else
		{
			DrawShowControls(executor, error);
		}
		ImGui::EndPopup();
	}
}
