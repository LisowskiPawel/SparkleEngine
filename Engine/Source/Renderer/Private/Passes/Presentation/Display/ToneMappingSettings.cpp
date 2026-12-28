// The console variable that selects the curve high dynamic range color is mapped to the display with.

#include "Passes/Presentation/Display/ToneMappingSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

static ConsoleVariable<EngineToneMapper> CVarToneMapper(
	"r.ToneMapping.Operator",
	EngineToneMapper::AcesApprox,
	"Display tone mapper. 0=Reinhard, 1=ACES approximate, 2=ACES fitted filmic.",
	ConsoleVariableScope::UserSetting);

EngineToneMapper GetToneMapper() noexcept
{
	auto toneMapper = CVarToneMapper.Get();
	return toneMapper;
}
