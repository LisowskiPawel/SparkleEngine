// Whether the sky is drawn and illuminates the scene.

#include "Scene/SkySettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

static ConsoleVariable<bool> CVarSkyEnabled("r.Scene.Sky.Enabled", true, "Render the sky and evaluate its environment illumination.");

bool IsSkyRenderingEnabled() noexcept
{
	const bool bSkyRenderingEnabled = CVarSkyEnabled.Get();
	return bSkyRenderingEnabled;
}
