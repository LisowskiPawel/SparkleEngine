#include "PCH.h"

#include "Settings/Rendering/RenderingDisplaySettingsSection.h"

#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Settings/EngineRenderingSettingsController.h"

#include <imgui.h>

void DrawDisplaySettingsSection(EngineRenderingSettingsController& settingsController, const char* filterText)
{
	const bool bDisplayOpen = RenderingSettingsUi::BeginSettingsCategory(filterText, "Display", "vsync high-performance adapter gpu");

	if (!bDisplayOpen)
	{
		return;
	}

	if (RenderingSettingsUi::BeginSettingsTable("##RenderingDisplaySettings"))
	{
		RenderingSettingsUi::DrawBooleanRow("##VSync", "VSync", settingsController, &EngineRenderingSettingsState::bVSync);

		RenderingSettingsUi::DrawBooleanRow("##PreferHighPerformanceAdapter", "Prefer high-performance adapter", settingsController, &EngineRenderingSettingsState::bPreferHighPerformanceAdapter);

		ImGui::EndTable();
	}
	ImGui::Dummy(ImVec2(0.0f, 4.0f));
}
