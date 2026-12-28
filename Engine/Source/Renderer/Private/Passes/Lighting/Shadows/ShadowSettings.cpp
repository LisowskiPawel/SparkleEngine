// The shadow settings: whether direct lights cast shadows and how shadow rays are traced.

#include "Passes/Lighting/Shadows/ShadowSettings.h"

#include "Passes/Lighting/DirectLightingSettings.h"

ConsoleVariable<bool> CVarDirectShadows("r.Lighting.Shadows.Direct", true, "Evaluate primary direct-light shadow visibility.");
ConsoleVariable<float> CVarRayTracedShadowMaxDistance("r.Lighting.Shadows.MaxRayDistance", 100000.0f, "Maximum ray distance for directional ray traced shadows.");

bool IsDirectShadowsActive() noexcept
{
	const bool bDirectShadowsActive = CVarDirectShadows.Get() && IsDirectLightingEnabled();
	return bDirectShadowsActive;
}
