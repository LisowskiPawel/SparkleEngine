// The lighting denoiser the device can run.

#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstruction.h"

static ConsoleVariable<LightingDenoiserKind> CVarLightingDenoiser(
	"r.Lighting.Denoising.Provider",
	LightingDenoiserKind::NvidiaDlssRayReconstruction,
	"Path-traced lighting: 0=Linear (no denoising), 1=NVIDIA DLSS Ray Reconstruction. Unsupported devices use Linear.",
	ConsoleVariableScope::UserSetting);

LightingDenoiserKind GetLightingDenoiser(RenderViewMode viewMode) noexcept
{
	// Debug views show the signals before denoising.
	const bool bRequestsReconstruction = viewMode == RenderViewMode::Lit && CVarLightingDenoiser.Get() == LightingDenoiserKind::NvidiaDlssRayReconstruction;
	const bool bUseRayReconstruction = bRequestsReconstruction && IsDlssRayReconstructionSupported();
	if (bUseRayReconstruction)
	{
		return LightingDenoiserKind::NvidiaDlssRayReconstruction;
	}

	return LightingDenoiserKind::Linear;
}

const char* GetLightingDenoiserName() noexcept
{
	const auto lightingDenoiserName = GetLightingDenoiser() == LightingDenoiserKind::NvidiaDlssRayReconstruction ? "NVIDIA DLSS Ray Reconstruction" : "Linear";
	return lightingDenoiserName;
}
