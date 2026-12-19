#include "Viewport/ViewportShowMenu.h"
#include "Icons/EditorIcon.h"

#include <imgui.h>

#include <array>
#include <algorithm>
#include <span>

struct ShowControl final
{
	const char* Label;
	const char* CVarName;
	EditorIcons::EditorIcon Icon;
};

static constexpr std::array<ShowControl, 15> showControls = {
	{
		{"Sky", "r.Sky.Enabled", EditorIcons::EditorIcon::Sky},
		{"Static Meshes", "r.Meshes.Static", EditorIcons::EditorIcon::StaticMesh},
		{"Skinned Meshes", "r.Meshes.Skinned", EditorIcons::EditorIcon::SkinnedMesh},
		{"Emissive", "r.Lighting.Emissive", EditorIcons::EditorIcon::ViewEmissive},
		{"Directional Lights", "r.Lighting.Lights.Directional", EditorIcons::EditorIcon::DirectionalLight},
		{"Point Lights", "r.Lighting.Lights.Point", EditorIcons::EditorIcon::PointLight},
		{"Spot Lights", "r.Lighting.Lights.Spot", EditorIcons::EditorIcon::SpotLight},
		{"Rect Lights", "r.Lighting.Lights.Rect", EditorIcons::EditorIcon::RectLight},
		{"Diffuse", "r.Lighting.Direct.Diffuse", EditorIcons::EditorIcon::ViewDirectDiffuse},
		{"Specular", "r.Lighting.Direct.Specular", EditorIcons::EditorIcon::ViewDirectSpecular},
		{"Subsurface", "r.Lighting.Direct.Subsurface", EditorIcons::EditorIcon::ViewDirectSubsurface},
		{"Diffuse", "r.Lighting.Indirect.Diffuse", EditorIcons::EditorIcon::ViewDirectDiffuse},
		{"Specular", "r.Lighting.Indirect.Specular", EditorIcons::EditorIcon::ViewDirectSpecular},
		{"Direct Shadows", "r.Lighting.Shadows.Direct", EditorIcons::EditorIcon::ViewAmbientOcclusion},
		{"Indirect Shadows", "r.Lighting.Shadows.Indirect", EditorIcons::EditorIcon::ViewAmbientOcclusion}
	}
};

struct ShowGroup final
{
	const char* Label;
	std::span<const ShowControl> Controls;
	bool bSubmenu;
};

static constexpr std::span controls(showControls);
static constexpr ShowGroup groups[] = {
	{"Common Show Flags", controls.first<4>(), false},
	{"Light Types", controls.subspan<4, 1>(), false},
	{"Local Lights", controls.subspan<5, 3>(), true},
	{"Direct Lighting", controls.subspan<8, 3>(), true},
	{"Indirect Lighting", controls.subspan<11, 2>(), true},
	{"Shadows", controls.last<2>(), true}
};

static CVarControlRequest BuildShowRequest(std::span<const ShowControl> selection, const char* value = nullptr)
{
	CVarControlRequest request;
	request.Operation = value ? CVarControlOperation::Set : CVarControlOperation::Query;
	request.Entries.reserve(selection.size());
	for (const ShowControl& control : selection)
	{
		request.Entries.push_back({control.CVarName, value ? value : ""});
	}
	return request;
}

static std::string CheckShowResponse(const CVarControlResult& result)
{
	if (!result.Error.empty())
	{
		return result.Error;
	}
	if (result.Values.size() != controls.size())
	{
		return "Show control query returned an incomplete response.";
	}
	for (std::size_t index = 0; index < controls.size(); ++index)
	{
		const auto& value = result.Values[index];
		const bool bMatches = value.Name == controls[index].CVarName && value.Type == "bool";
		const bool bBoolean = value.Value == "true" || value.Value == "false";
		if (!bMatches || !bBoolean)
		{
			return "Invalid show control response: " + value.Name;
		}
	}
	return {};
}

static void SetShowControls(const CVarControlExecutor& executor, std::span<const ShowControl> selection, bool bEnabled, std::string& error)
{
	error = executor(BuildShowRequest(selection, bEnabled ? "true" : "false")).Error;
}

static void DrawShowControl(const ShowControl& control, bool bEnabled, const CVarControlExecutor& executor, std::string& error)
{
	const std::string label = EditorIcons::MakeIconLabel(control.Icon, control.Label);
	if (ImGui::Selectable(label.c_str(), bEnabled, ImGuiSelectableFlags_NoAutoClosePopups))
	{
		SetShowControls(executor, std::span(&control, 1), !bEnabled, error);
	}
}

static void DrawShowGroup(const ShowGroup& group, std::span<const CVarControlValue> values, const CVarControlExecutor& executor, std::string& error)
{
	if (group.bSubmenu)
	{
		if (!ImGui::BeginMenu(group.Label))
		{
			return;
		}
		const auto enabledCount = std::ranges::count_if(values, [](const CVarControlValue& value) { return value.Value == "true"; });
		const bool bAnyEnabled = enabledCount != 0;
		const bool bAllEnabled = enabledCount == std::ssize(values);
		const bool bMixed = bAnyEnabled && !bAllEnabled;
		if (ImGui::Selectable(bMixed ? "All (mixed)" : "All", bAllEnabled, ImGuiSelectableFlags_NoAutoClosePopups))
		{
			SetShowControls(executor, group.Controls, !bAnyEnabled, error);
		}
		ImGui::Separator();
	}
	else
	{
		ImGui::SeparatorText(group.Label);
	}

	for (std::size_t index = 0; index < values.size(); ++index)
	{
		DrawShowControl(group.Controls[index], values[index].Value == "true", executor, error);
	}
	if (group.bSubmenu)
	{
		ImGui::EndMenu();
	}
}

static void DrawShowMenuContents(const CVarControlExecutor& executor, bool bDisableInteraction, std::string& error)
{
	const CVarControlResult result = executor ? executor(BuildShowRequest(controls)) : CVarControlResult{.Error = "Host control executor is missing."};
	const std::string queryError = CheckShowResponse(result);
	if (!queryError.empty())
	{
		ImGui::TextWrapped("Show controls unavailable: %s", queryError.c_str());
		return;
	}

	ImGui::BeginDisabled(bDisableInteraction);
	if (ImGui::Selectable("Use Defaults", false, ImGuiSelectableFlags_NoAutoClosePopups))
	{
		SetShowControls(executor, controls, true, error);
	}
	std::span<const CVarControlValue> remaining = result.Values;
	for (const ShowGroup& group : groups)
	{
		DrawShowGroup(group, remaining.first(group.Controls.size()), executor, error);
		remaining = remaining.subspan(group.Controls.size());
	}
	ImGui::EndDisabled();
}

void DrawViewportShowMenu(const CVarControlExecutor& executor, bool bDisableInteraction, std::string& error)
{
	ImGui::BeginDisabled(bDisableInteraction);
	const std::string showLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::EyeVisible, "Show");
	if (ImGui::Button(showLabel.c_str()))
	{
		ImGui::OpenPopup("ViewportShowMenu");
	}
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Shared rendering controls for all viewports.");
	if (!ImGui::BeginPopup("ViewportShowMenu"))
	{
		return;
	}
	DrawShowMenuContents(executor, bDisableInteraction, error);

	if (!error.empty())
	{
		ImGui::Separator();
		ImGui::TextWrapped("Show edit rejected: %s", error.c_str());
	}
	ImGui::EndPopup();
}
