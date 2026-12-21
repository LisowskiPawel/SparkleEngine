#include "PCH.h"
#include "Settings/EngineRenderingSettingsControls.h"

#include "View/ViewportDisplayCVars.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "Debug/RendererCVars.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "RHI/Public/CVars/RHICVars.h"
#include "Upscaling/UpscalerSettings.h"
#include "Core/Public/Diagnostics/Error.h"

#include <type_traits>

template <typename TState, typename TVisitor> static void VisitControlledSettings(TState& state, TVisitor&& visit)
{
	visit(CVarVSync, state.bVSync);
	visit(CVarPreferHighPerformanceAdapter, state.bPreferHighPerformanceAdapter);
	visit(CVarToneMapper, state.ToneMapper);
	visit(CVarExposureMode, state.Exposure.Mode);
	visit(CVarExposureMeteringMethod, state.Exposure.MeteringMethod);
	visit(CVarManualExposure, state.Exposure.ManualExposure);
	visit(CVarExposureCompensation, state.Exposure.Compensation);
	visit(CVarExposureTargetLuminance, state.Exposure.TargetLuminance);
	visit(CVarExposureMin, state.Exposure.Minimum);
	visit(CVarExposureMax, state.Exposure.Maximum);
	visit(CVarExposureAdaptationSpeedUp, state.Exposure.AdaptationSpeedUp);
	visit(CVarExposureAdaptationSpeedDown, state.Exposure.AdaptationSpeedDown);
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
	auto state = CaptureEngineRenderingSettings();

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
