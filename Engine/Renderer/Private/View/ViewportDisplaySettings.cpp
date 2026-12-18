#include "PCH.h"

#include "View/ViewportDisplaySettings.h"

#include "View/ViewportDisplayCVars.h"

ResolvedViewportDisplaySettings ResolvedViewportDisplaySettings::Resolve(const ViewportExposureOverrides& overrides) noexcept
{
	return ResolvedViewportDisplaySettings{
	    .ToneMapper = CVarToneMapper.Get(),
	    .ExposureMode = overrides.bOverrideMode ? overrides.Mode : CVarExposureMode.Get(),
	    .ExposureMeteringMethod = overrides.bOverrideMeteringMethod ? overrides.MeteringMethod : CVarExposureMeteringMethod.Get(),
	    .ManualExposure = overrides.bOverrideManualExposure ? overrides.ManualExposure : CVarManualExposure.Get(),
	    .ExposureCompensation = overrides.bOverrideCompensation ? overrides.Compensation : CVarExposureCompensation.Get(),
	    .ExposureTargetLuminance = overrides.bOverrideTargetLuminance ? overrides.TargetLuminance : CVarExposureTargetLuminance.Get(),
	    .ExposureMin = overrides.bOverrideMinimum ? overrides.Minimum : CVarExposureMin.Get(),
	    .ExposureMax = overrides.bOverrideMaximum ? overrides.Maximum : CVarExposureMax.Get(),
	    .ExposureAdaptationSpeedUp = overrides.bOverrideAdaptationSpeedUp ? overrides.AdaptationSpeedUp : CVarExposureAdaptationSpeedUp.Get(),
	    .ExposureAdaptationSpeedDown = overrides.bOverrideAdaptationSpeedDown ? overrides.AdaptationSpeedDown : CVarExposureAdaptationSpeedDown.Get()};
}
