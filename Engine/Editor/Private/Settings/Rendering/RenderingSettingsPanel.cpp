#include "PCH.h"

#include "Settings/Rendering/RenderingSettingsPanel.h"

#include "Settings/Rendering/RenderingDisplaySettingsSection.h"
#include "Settings/Rendering/RenderingExposureSettingsSection.h"
#include "Settings/Rendering/RenderingGeometrySettingsSection.h"
#include "Settings/Rendering/RenderingRayReconstructionSettingsSection.h"
#include "Settings/Rendering/RenderingRayTracingSceneSettingsSection.h"
#include "Settings/Rendering/RenderingToneMappingSettingsSection.h"
#include "Settings/Rendering/RenderingUpscalingSettingsSection.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "Style/SparkleUiPalette.h"
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
  #include "Viewport/ExternalCapture/ExternalCaptureSettingsSection.h"
#endif

#include <imgui.h>

#include <string>

void DrawRenderingSettings(EngineRenderingSettingsController& settings, bool bDisableInteraction, const char* filterText)
{
	if (settings.HasPendingRestart())
	{
		const std::string restartMessage = settings.BuildPendingRestartMessage();
		ImGui::PushStyleColor(ImGuiCol_Text, SparkleUiPalette::AccentStrong());
		ImGui::TextWrapped("%s", restartMessage.c_str());
		ImGui::PopStyleColor();
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}

	if (!settings.GetLastError().empty())
	{
		ImGui::TextWrapped("Settings were not saved: %s", settings.GetLastError().c_str());
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}
	ImGui::BeginDisabled(bDisableInteraction);
	DrawDisplaySettingsSection(settings, filterText);
	DrawExposureSettingsSection(settings, filterText);
	DrawToneMappingSettingsSection(settings, filterText);
	DrawGeometrySettingsSection(settings, filterText);
	DrawRayReconstructionSettingsSection(settings, filterText);
	DrawUpscalingSettingsSection(settings, filterText);
	DrawRayTracingSceneSettingsSection(settings, filterText);
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	DrawExternalCaptureSettingsSection(settings, filterText);
#endif

	ImGui::EndDisabled();
}
