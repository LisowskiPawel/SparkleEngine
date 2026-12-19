#include "Scene/Inspection/SceneSkyInspector.h"

#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"
#include "World/SkyEnvironment.h"

#include <imgui.h>

static bool EditSkyRendering(SkyEnvironment& sky)
{
	const SkyEnvironment defaults;
	bool bChanged = EditorWidgets::EditDetailsCheckbox("Enabled", sky.bEnabled, &defaults.bEnabled);
	float color[3] = {sky.color.x, sky.color.y, sky.color.z};
	const float defaultColor[3] = {1.0f, 1.0f, 1.0f};
	if (EditorWidgets::EditDetailsColor3("Color", color, defaultColor))
	{
		sky.color = {color[0], color[1], color[2]};
		bChanged = true;
	}

	bChanged |= EditorWidgets::EditDetailsFloat("Brightness", sky.brightness, 0.01f, 0.0f, 0.0f, "%.3f", &defaults.brightness);
	if (EditorWidgets::EditDetailsText("Texture", sky.skyTexture.texturePath, &defaults.skyTexture.texturePath))
	{
		sky.skyTexture.textureGroup = TextureGroup::HdrColor;
		bChanged = true;
	}
	return bChanged;
}

void SceneSkyInspector::Build(const std::optional<SkyEnvironment>& current, EditorTransactionHistory& transactionHistory)
{
	if (!ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	bool bOverride = current.has_value();
	if (ImGui::Checkbox("Override Default", &bOverride))
	{
		const auto edited = bOverride ? std::optional(SkyEnvironment{}) : std::nullopt;
		transactionHistory.Execute(SetSkyEnvironmentCommand{edited}, SetSkyEnvironmentCommand{current});
		return;
	}
	if (!current)
	{
		return;
	}

	SkyEnvironment after = *current;
	if (EditSkyRendering(after))
	{
		transactionHistory.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{current}, SceneEditInteraction::Continuous);
	}
}
