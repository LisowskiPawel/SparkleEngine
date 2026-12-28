// The lighting denoiser setting.

#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"

ConsoleVariable<LightingDenoiserKind> CVarLightingDenoiser(
	"r.Lighting.Denoiser",
	LightingDenoiserKind::NvidiaDlssRayReconstruction,
	"Denoiser of the path-traced lighting: 0=Linear accumulation, 1=NVIDIA DLSS Ray Reconstruction. A denoiser the device does not support is replaced by Linear.",
	ConsoleVariableScope::UserSetting);
