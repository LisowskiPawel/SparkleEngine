#include "PCH.h"
#include "Settings/EngineRenderingSettingsControls.h"

#include "View/ViewportDisplayCVars.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "Debug/RendererCVars.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "RHI/Public/CVars/RHICVars.h"
#include "Upscaling/UpscalerSettings.h"
#include "Renderer/Public/ExternalCapture/ExternalCaptureStartup.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "Core/Public/Diagnostics/Error.h"

#include <type_traits>

template <typename TState, typename TVisitor> static void VisitControlledSettings(TState& state, TVisitor&& visit)
{
	visit(CVarVSync, state.bVSync);
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	visit(CVarExternalCaptureStartupProvider, state.StartupCaptureProvider);
#endif
	visit(CVarPreferHighPerformanceAdapter, state.bPreferHighPerformanceAdapter);
	visit(CVarToneMapper, state.ToneMapper);
	visit(CVarExposureMode, state.ExposureMode);
	visit(CVarExposureMeteringMethod, state.ExposureMeteringMethod);
	visit(CVarManualExposure, state.ManualExposure);
	visit(CVarExposureCompensation, state.ExposureCompensation);
	visit(CVarExposureTargetLuminance, state.ExposureTargetLuminance);
	visit(CVarExposureMin, state.ExposureMin);
	visit(CVarExposureMax, state.ExposureMax);
	visit(CVarExposureAdaptationSpeedUp, state.ExposureAdaptationSpeedUp);
	visit(CVarExposureAdaptationSpeedDown, state.ExposureAdaptationSpeedDown);
	visit(CVarRendererMeshAutoBatching, state.bMeshAutoBatching);
	visit(CVarUpscalerProvider, state.UpscalerProvider);
	visit(CVarUpscalerQualityMode, state.UpscalerQualityMode);
	visit(CVarRayReconstructionMode, state.RayReconstructionMode);
	visit(CVarGBufferAlgorithm, state.SelectedGBufferAlgorithm);
	visit(CVarRayTracingTlasRefit, state.bRefitTlas);
}

EngineRenderingSettingsState CaptureEngineRenderingSettings() noexcept
{
	EngineRenderingSettingsState state;
	VisitControlledSettings(state, [](const auto& cvar, auto& value) noexcept { value = cvar.Get(); });
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	state.bCaptureToolsInstalled = HasInstalledExternalCaptureProvider();
#endif
	return state;
}

void ApplyEngineRenderingSettings(const EngineRenderingSettingsState& state) noexcept
{
	VisitControlledSettings(
	    state,
	    [](auto& cvar, const auto& value) noexcept
	    {
		    if (cvar.Get() != value)
		    {
			    cvar.Set(value);
		    }
	    });
}

void EngineRenderingConfig::Apply(std::span<const CVarControlEntry> entries)
{
	EngineRenderingSettingsState state;
	VisitControlledSettings(state, [](const auto& cvar, auto& value) noexcept { value = cvar.Get(); });

	bool bHasSettings = false;
	for (const auto& entry : entries)
	{
		VisitControlledSettings(
		    state,
		    [&](const auto& cvar, auto& value)
		    {
			    if (entry.Name != cvar.GetName())
			    {
				    return;
			    }
			    std::string error;
			    if (!cvar.ParseValue(entry.Value, value, error))
			    {
				    throw Diagnostics::Error("Invalid " + entry.Name + ": " + error);
			    }
			    bHasSettings = true;
		    });
	}
	if (!bHasSettings)
	{
		throw Diagnostics::Error("No valid rendering settings");
	}
	VisitControlledSettings(state, [](auto& cvar, auto value) noexcept { cvar.Set(value); });
}

std::vector<CVarControlEntry> EngineRenderingConfig::Encode(const EngineRenderingSettingsState& state)
{
	std::vector<CVarControlEntry> entries;
	VisitControlledSettings(
	    state,
	    [&](const auto& cvar, auto value)
	    {
		    if constexpr (std::is_enum_v<decltype(value)>)
		    {
			    entries.push_back({std::string(cvar.GetName()), std::to_string(static_cast<std::underlying_type_t<decltype(value)>>(value))});
		    }
		    else
		    {
			    entries.push_back({std::string(cvar.GetName()), std::to_string(value)});
		    }
	    });

	return entries;
}
