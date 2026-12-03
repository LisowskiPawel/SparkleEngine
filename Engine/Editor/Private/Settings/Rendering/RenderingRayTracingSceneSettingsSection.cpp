#include "PCH.h"

#include "Settings/Rendering/RenderingRayTracingSceneSettingsSection.h"

#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Settings/EngineRenderingSettingsController.h"

#include <imgui.h>

void DrawRayTracingSceneSettingsSection(EngineRenderingSettingsController& settingsController, const char* filterText)
{
	const bool bRayTracingSceneOpen = RenderingSettingsUi::BeginSettingsCategory(filterText, "Ray Tracing Scene", "ray tracing scene tlas refit acceleration structure");

	if (!bRayTracingSceneOpen)
	{
		return;
	}

	if (RenderingSettingsUi::BeginSettingsTable("##RenderingRayTracingSceneSettings"))
	{
		RenderingSettingsUi::DrawBooleanRow("##RefitTlas", "Refit TLAS", settingsController, &EngineRenderingSettingsState::bRefitTlas);
		ImGui::EndTable();
	}
}
