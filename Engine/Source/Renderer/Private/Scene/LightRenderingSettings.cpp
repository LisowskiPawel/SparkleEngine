// Console variables that switch each kind of analytic light on or off.

#include "Scene/LightRenderingSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

static ConsoleVariable<bool> CVarDirectionalLights("r.Scene.Lights.Directional", true, "Evaluate directional lights.");
static ConsoleVariable<bool> CVarPointLights("r.Scene.Lights.Point", true, "Evaluate point lights.");
static ConsoleVariable<bool> CVarSpotLights("r.Scene.Lights.Spot", true, "Evaluate spot lights.");
static ConsoleVariable<bool> CVarRectLights("r.Scene.Lights.Rect", true, "Evaluate rectangular area lights.");

bool IsLightRenderingEnabled(SceneLightKind kind) noexcept
{
	switch (kind)
	{
		case SceneLightKind::Directional:
			return CVarDirectionalLights.Get();
		case SceneLightKind::Point:
			return CVarPointLights.Get();
		case SceneLightKind::Spot:
			return CVarSpotLights.Get();
		case SceneLightKind::Rect:
			return CVarRectLights.Get();
		case SceneLightKind::Unknown:
			return false;
	}
	return false;
}
