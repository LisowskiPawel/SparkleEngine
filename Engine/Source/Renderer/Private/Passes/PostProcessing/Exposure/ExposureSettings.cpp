// The exposure a view is displayed with: the engine-wide console variables, unless the viewport overrides them.

#include "Passes/PostProcessing/Exposure/ExposureSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

#include <algorithm>

static constexpr EngineExposureSettings kExposureDefaults;

static ConsoleVariable<EngineExposureMode> CVarExposureMode(
	"r.Exposure.Mode",
	kExposureDefaults.Mode,
	"Exposure source. 0=manual exposure value, 1=automatic scene luminance metering.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarManualEv100(
	"r.Exposure.Manual.Ev100",
	kExposureDefaults.ManualEv100,
	"Exposure value at ISO 100 used when r.Exposure.Mode is manual.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarExposureCompensation(
	"r.Exposure.Compensation",
	kExposureDefaults.Compensation,
	"Exposure compensation in EV stops applied after manual or automatic exposure.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarExposureTargetLuminance(
	"r.Exposure.Automatic.TargetLuminance",
	kExposureDefaults.TargetLuminance,
	"Automatic exposure target scene luminance after metering.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarMinimumEv100(
	"r.Exposure.Automatic.MinEv100",
	kExposureDefaults.MinimumEv100,
	"Lowest exposure value automatic exposure adapts to, which bounds how bright dark scenes become.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarMaximumEv100(
	"r.Exposure.Automatic.MaxEv100",
	kExposureDefaults.MaximumEv100,
	"Highest exposure value automatic exposure adapts to, which bounds how dark bright scenes become.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarExposureAdaptationSpeedUp(
	"r.Exposure.Automatic.AdaptationSpeedUp",
	kExposureDefaults.AdaptationSpeedUp,
	"Automatic exposure adaptation speed in inverse seconds when target exposure increases.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<float> CVarExposureAdaptationSpeedDown(
	"r.Exposure.Automatic.AdaptationSpeedDown",
	kExposureDefaults.AdaptationSpeedDown,
	"Automatic exposure adaptation speed in inverse seconds when target exposure decreases.",
	ConsoleVariableScope::UserSetting);

EngineExposureSettings ResolveExposureSettings(const ViewportExposureOverrides& overrides) noexcept
{
	const EngineExposureSettings& values = overrides.Values;
	EngineExposureSettings exposureSettings = {
		.Mode = overrides.bOverrideMode ? values.Mode : CVarExposureMode.Get(),
		.ManualEv100 = overrides.bOverrideManualEv100 ? values.ManualEv100 : CVarManualEv100.Get(),
		.Compensation = overrides.bOverrideCompensation ? values.Compensation : CVarExposureCompensation.Get(),
		.TargetLuminance = overrides.bOverrideTargetLuminance ? values.TargetLuminance : CVarExposureTargetLuminance.Get(),
		.MinimumEv100 = overrides.bOverrideMinimumEv100 ? values.MinimumEv100 : CVarMinimumEv100.Get(),
		.MaximumEv100 = overrides.bOverrideMaximumEv100 ? values.MaximumEv100 : CVarMaximumEv100.Get(),
		.AdaptationSpeedUp = overrides.bOverrideAdaptationSpeedUp ? values.AdaptationSpeedUp : CVarExposureAdaptationSpeedUp.Get(),
		.AdaptationSpeedDown = overrides.bOverrideAdaptationSpeedDown ? values.AdaptationSpeedDown : CVarExposureAdaptationSpeedDown.Get()};
	
	exposureSettings.MaximumEv100 = std::max(exposureSettings.MinimumEv100, exposureSettings.MaximumEv100);
	return exposureSettings;
}
