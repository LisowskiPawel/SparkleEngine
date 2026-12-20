#include "Viewport/ViewportShowMenu.h"

#include "Icons/EditorGlyphs.h"

#include <imgui.h>

#include <span>
#include <utility>

struct ShowControl final
{
	const char* Label;
	const char* Name;
	const char* Glyph;
};

static constexpr ShowControl commonControls[] = {
	{"Sky", "r.Sky.Enabled", EditorGlyphs::Sky},
	{"Static Meshes", "r.Meshes.Static", EditorGlyphs::StaticMesh},
	{"Skinned Meshes", "r.Meshes.Skinned", EditorGlyphs::SkinnedMesh},
	{"Emissive", "r.Lighting.Emissive", EditorGlyphs::ViewEmissive}
};

static constexpr ShowControl directionalLightControl[] = {{"Directional Lights", "r.Lighting.Lights.Directional", EditorGlyphs::DirectionalLight}};

static constexpr ShowControl localLightControls[] = {
	{"Point Lights", "r.Lighting.Lights.Point", EditorGlyphs::PointLight},
	{"Spot Lights", "r.Lighting.Lights.Spot", EditorGlyphs::SpotLight},
	{"Rect Lights", "r.Lighting.Lights.Rect", EditorGlyphs::RectLight}
};

static constexpr ShowControl directLightingControls[] = {
	{"Diffuse", "r.Lighting.Direct.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{"Specular", "r.Lighting.Direct.Specular", EditorGlyphs::ViewDirectSpecular},
	{"Subsurface", "r.Lighting.Direct.Subsurface", EditorGlyphs::ViewDirectSubsurface}
};

static constexpr ShowControl indirectLightingControls[] = {
	{"Diffuse", "r.Lighting.Indirect.Diffuse", EditorGlyphs::ViewDirectDiffuse},
	{"Specular", "r.Lighting.Indirect.Specular", EditorGlyphs::ViewDirectSpecular}
};

static constexpr ShowControl shadowControls[] = {
	{"Direct Shadows", "r.Lighting.Shadows.Direct", EditorGlyphs::ViewAmbientOcclusion},
	{"Indirect Shadows", "r.Lighting.Shadows.Indirect", EditorGlyphs::ViewAmbientOcclusion}
};

struct ShowMenuGroup final
{
	const char* Section;
	const char* Submenu;
	const char* Glyph;
	std::span<const ShowControl> Controls;
};

static constexpr ShowMenuGroup showGroups[] = {
	{"Common Show Flags", nullptr, nullptr, commonControls},
	{"Light Types", nullptr, nullptr, directionalLightControl},
	{nullptr, "Local Lights", EditorGlyphs::PointLight, localLightControls},
	{"Lighting Components", "Direct Lighting", EditorGlyphs::DirectionalLight, directLightingControls},
	{nullptr, "Indirect Lighting", EditorGlyphs::Light, indirectLightingControls},
	{"Lighting Features", "Shadows", EditorGlyphs::ViewAmbientOcclusion, shadowControls}
};

static void AppendShowEntries(CVarControlRequest& request, std::span<const ShowControl> controls, const char* value)
{
	for (const ShowControl& control : controls)
	{
		request.Entries.push_back({control.Name, value});
	}
}

static bool IsAvailable(const ShowControl& control, const CVarControlValue& value)
{
	const bool bMatches = value.Name == control.Name && value.Type == "bool";
	const bool bBoolean = value.Value == "true" || value.Value == "false";
	return bMatches && bBoolean;
}

static void DrawShowOptions(std::span<const ShowControl> controls, std::span<const CVarControlValue> values, CVarControlRequest& changes)
{
	for (std::size_t index = 0; index < controls.size(); ++index)
	{
		const auto& control = controls[index];
		if (!IsAvailable(control, values[index]))
		{
			ImGui::TextDisabled("%s unavailable", control.Label);
			continue;
		}

		const std::string label = EditorGlyphs::Label(control.Glyph, control.Label);
		bool bEnabled = values[index].Value == "true";
		if (ImGui::Checkbox(label.c_str(), &bEnabled))
		{
			changes.Entries.push_back({control.Name, bEnabled ? "true" : "false"});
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
		DrawShowOptions(group.Controls, values, changes);
		return;
	}

	const std::string label = EditorGlyphs::Label(group.Glyph, group.Submenu);
	if (!ImGui::BeginMenu(label.c_str()))
	{
		return;
	}

	unsigned int enabledOptions = 0;
	unsigned int allOptions = 0;
	bool bComplete = true;
	for (std::size_t index = 0; index < values.size(); ++index)
	{
		const auto& value = values[index];
		enabledOptions = (enabledOptions << 1) | (value.Value == "true" ? 1u : 0u);
		allOptions = (allOptions << 1) | 1u;
		bComplete &= IsAvailable(group.Controls[index], value);
	}
	const bool bAnyEnabled = enabledOptions != 0;
	ImGui::BeginDisabled(!bComplete);
	if (ImGui::CheckboxFlags("All", &enabledOptions, allOptions))
	{
		AppendShowEntries(changes, group.Controls, bAnyEnabled ? "false" : "true");
	}
	ImGui::EndDisabled();
	ImGui::Separator();
	DrawShowOptions(group.Controls, values, changes);
	ImGui::EndMenu();
}

static CVarControlResult QueryShowControls(const CVarControlExecutor& executor)
{
	CVarControlRequest query{.Operation = CVarControlOperation::Query};
	for (const ShowMenuGroup& group : showGroups)
	{
		AppendShowEntries(query, group.Controls, "");
	}

	const auto expectedCount = query.Entries.size();
	CVarControlResult response = executor(std::move(query));
	if (response.Error.empty() && response.Values.size() != expectedCount)
	{
		response.Error = "Incomplete response";
	}
	return response;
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
	static const std::string resetLabel = EditorGlyphs::Label(EditorGlyphs::Reset, "Use Defaults");
	const bool bReset = ImGui::Button(resetLabel.c_str());
	std::span<const CVarControlValue> remaining(response.Values);
	for (const ShowMenuGroup& group : showGroups)
	{
		if (bReset)
		{
			AppendShowEntries(changes, group.Controls, "true");
		}
		DrawShowGroup(group, remaining.first(group.Controls.size()), changes);
		remaining = remaining.subspan(group.Controls.size());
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
	const bool bDisabled = bDisableInteraction || !executor;
	static const std::string showLabel = EditorGlyphs::Label(EditorGlyphs::EyeVisible, "Show");
	ImGui::BeginDisabled(bDisabled);
	if (ImGui::Button(showLabel.c_str()))
	{
		ImGui::OpenPopup("ViewportShowMenu");
	}
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Shared rendering controls for all viewports.");

	if (ImGui::BeginPopup("ViewportShowMenu"))
	{
		if (bDisabled)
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
