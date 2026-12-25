// The ray-reconstruction setting and the rule for when a view uses it.

#include "Providers/RayReconstructionSettings.h"

ConsoleVariable<EngineRayReconstructionMode> CVarRayReconstructionMode(
	"r.RayReconstruction.Mode",
	EngineRayReconstructionMode::Off,
	"Renderer ray reconstruction mode: 0=Off, 1=NVIDIA DLSS Ray Reconstruction.",
	ConsoleVariableScope::UserSetting);

bool ShouldUseRayReconstruction(RenderViewMode viewMode) noexcept
{
	return viewMode == RenderViewMode::Lit && CVarRayReconstructionMode.Get() != EngineRayReconstructionMode::Off;
}
