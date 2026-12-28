// Lets the user move through the hours of the day that light the level.

#include "Viewport/ViewportPanel.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>

#include <cmath>
#include <format>

void ViewportPanel::DrawTimeOfDaySlider()
{
	static constexpr const char* variable = "r.World.TimeOfDay.SolarHour";
	float hour = ReadConsoleVariableFloat(variable);
	const auto rounded = std::lround(hour * 60.0f);
	const int minutes = static_cast<int>(rounded);
	const std::string clock = std::format("{:02}:{:02}", minutes / 60, minutes % 60);

	ImGui::SetNextItemWidth(200.0f * ImGui::GetStyle().FontScaleDpi);
	const bool bMoved = ImGui::SliderFloat("##ViewportTimeOfDay", &hour, 0.0f, 24.0f, clock.c_str(), ImGuiSliderFlags_NoInput);
	ImGui::SetItemTooltip("Solar hour that sets the sky and the sun. A level with a sky texture of its own keeps its light.");
	if (bMoved)
	{
		// Every hour on the slider is one the variable accepts, so there is no error to show.
		m_variables({.Operation = ConsoleVariableControlOperation::Set, .Entries = {{variable, ConsoleVariable<float>::FormatValue(hour)}}});
	}
}
