// The console variable that selects the curve high dynamic range color is mapped to the display with.

#include "Passes/Presentation/Display/ToneMappingSettings.h"

ConsoleVariable<EngineToneMapper> CVarToneMapper(
	"r.ToneMapper",
	EngineToneMapper::AcesApprox,
	"Display tone mapper. 0=Reinhard, 1=ACES approximate, 2=ACES fitted filmic.",
	ConsoleVariableScope::UserSetting);
