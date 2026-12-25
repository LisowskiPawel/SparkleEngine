#include "View/ViewportDisplayCVars.h"

static constexpr EngineExposureSettings kExposureDefaults;

ConsoleVariable<EngineToneMapper> CVarToneMapper("r.ToneMapper", EngineToneMapper::AcesApprox, "Display tone mapper. 0=Reinhard, 1=ACES approximate, 2=ACES fitted filmic.", ConsoleVariableScope::UserSetting);

ConsoleVariable<EngineExposureMode> CVarExposureMode("r.Exposure.Mode", kExposureDefaults.Mode, "Exposure source. 0=manual multiplier, 1=automatic scene luminance metering.", ConsoleVariableScope::UserSetting);

ConsoleVariable<EngineExposureMeteringMethod> CVarExposureMeteringMethod(
	"r.Exposure.MeteringMethod",
	kExposureDefaults.MeteringMethod,
	"Automatic exposure metering path. 0=histogram, 1=downsample pyramid.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarManualExposure("r.Exposure.Manual", kExposureDefaults.ManualExposure, "Manual linear exposure multiplier used when r.Exposure.Mode is manual.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureCompensation("r.Exposure.Compensation", kExposureDefaults.Compensation, "Exposure compensation in EV stops applied after manual or automatic exposure.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureTargetLuminance("r.Exposure.TargetLuminance", kExposureDefaults.TargetLuminance, "Automatic exposure target scene luminance after metering.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureMin("r.Exposure.Min", kExposureDefaults.Minimum, "Minimum linear exposure multiplier after metering and compensation.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureMax("r.Exposure.Max", kExposureDefaults.Maximum, "Maximum linear exposure multiplier after metering and compensation.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureAdaptationSpeedUp("r.Exposure.AdaptationSpeedUp",
                                                     kExposureDefaults.AdaptationSpeedUp,
                                                     "Automatic exposure adaptation speed in inverse seconds when target exposure increases.", ConsoleVariableScope::UserSetting);

ConsoleVariable<float> CVarExposureAdaptationSpeedDown("r.Exposure.AdaptationSpeedDown",
                                                       kExposureDefaults.AdaptationSpeedDown,
                                                       "Automatic exposure adaptation speed in inverse seconds when target exposure decreases.", ConsoleVariableScope::UserSetting);
