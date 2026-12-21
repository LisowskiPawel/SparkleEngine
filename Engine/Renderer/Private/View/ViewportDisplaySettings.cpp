#include "PCH.h"

#include "View/ViewportDisplaySettings.h"

#include "View/ViewportDisplayCVars.h"

ResolvedViewportDisplaySettings ResolvedViewportDisplaySettings::Resolve(const ViewportExposureOverrides& overrides) noexcept
{
	const auto& values = overrides.Values;
	return {
	    .ToneMapper = CVarToneMapper.Get(),
	    .Exposure{
	        .Mode = overrides.bOverrideMode ? values.Mode : CVarExposureMode.Get(),
	        .MeteringMethod = overrides.bOverrideMeteringMethod ? values.MeteringMethod : CVarExposureMeteringMethod.Get(),
	        .ManualExposure = overrides.bOverrideManualExposure ? values.ManualExposure : CVarManualExposure.Get(),
	        .Compensation = overrides.bOverrideCompensation ? values.Compensation : CVarExposureCompensation.Get(),
	        .TargetLuminance = overrides.bOverrideTargetLuminance ? values.TargetLuminance : CVarExposureTargetLuminance.Get(),
	        .Minimum = overrides.bOverrideMinimum ? values.Minimum : CVarExposureMin.Get(),
	        .Maximum = overrides.bOverrideMaximum ? values.Maximum : CVarExposureMax.Get(),
	        .AdaptationSpeedUp = overrides.bOverrideAdaptationSpeedUp ? values.AdaptationSpeedUp : CVarExposureAdaptationSpeedUp.Get(),
	        .AdaptationSpeedDown = overrides.bOverrideAdaptationSpeedDown ? values.AdaptationSpeedDown : CVarExposureAdaptationSpeedDown.Get()
	    }
	};
}
