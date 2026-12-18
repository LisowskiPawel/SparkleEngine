#include "PCH.h"
#include "Scene/Inspection/SceneSkyInspector.h"

#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"
#include "World/SkyEnvironment.h"

#include <string>

static bool EditSkyRendering(SkyEnvironment& sky)
{
	if (!EditorWidgets::DrawDetailsCategory("Rendering"))
	{
		return false;
	}

	const bool bDefaultEnabled = true;
	bool bChanged = EditorWidgets::EditDetailsCheckbox("Enabled", sky.bEnabled, &bDefaultEnabled);
	float color[3] = {sky.color.x, sky.color.y, sky.color.z};
	const float defaultColor[3] = {1.0f, 1.0f, 1.0f};
	if (EditorWidgets::EditDetailsColor3("Color", color, defaultColor))
	{
		sky.color = {color[0], color[1], color[2]};
		bChanged = true;
	}

	const float defaultBrightness = 1.0f;
	bChanged |= EditorWidgets::EditDetailsFloat("Brightness", sky.brightness, 0.01f, 0.0f, 0.0f, "%.3f", &defaultBrightness);

	const std::string defaultTexture;
	if (EditorWidgets::EditDetailsText("Texture", sky.skyTexture.texturePath, &defaultTexture))
	{
		sky.skyTexture.textureGroup = TextureGroup::HdrColor;
		bChanged = true;
	}
	return bChanged;
}

void SceneSkyInspector::Build(const std::optional<SkyEnvironment>& current, EditorTransactionHistory& transactionHistory) noexcept
{
	if (EditorWidgets::DrawDetailsCategory("Sky"))
	{
		bool bHasSky = current.has_value();
		const bool bDefaultHasSky = false;
		if (EditorWidgets::EditDetailsCheckbox("Override Default", bHasSky, &bDefaultHasSky))
		{
			const auto after = bHasSky ? std::optional<SkyEnvironment>{SkyEnvironment{}} : std::nullopt;
			transactionHistory.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{current});
			return;
		}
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
