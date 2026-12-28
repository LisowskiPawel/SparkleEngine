// The lighting denoiser setting.

#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"

ConsoleVariable<LightingDenoiserKind> CVarLightingDenoiser(
	"r.Lighting.Denoiser",
	LightingDenoiserKind::NvidiaDlssRayReconstruction,
	"Path-traced lighting: 0=Filtered copy (no denoising), 1=NVIDIA DLSS Ray Reconstruction. Unsupported devices use a filtered copy.",
	ConsoleVariableScope::UserSetting);
