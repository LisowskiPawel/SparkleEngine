// Tone Mapping controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Renderer/Public/Passes/Presentation/Display/ToneMapper.h"
#include "Settings/ConsoleVariableWidgets.h"

void DrawToneMappingSettings(ConsoleVariableControlRequest& edits)
{
	static constexpr ComboOption ToneMapperOptions[] = {
		{"Reinhard", static_cast<int>(EngineToneMapper::Reinhard)},
		{"ACES approximate", static_cast<int>(EngineToneMapper::AcesApprox)},
		{"ACES fitted filmic", static_cast<int>(EngineToneMapper::AcesFilmic)},
	};
	DrawConsoleVariableCombo("Tone mapper", "r.ToneMapping.Operator", ToneMapperOptions, edits);
}
