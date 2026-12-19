#include "Viewport/ExternalCapture/ExternalCaptureSettingsSection.h"
#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Settings/EngineRenderingSettingsController.h"

#include <imgui.h>

void DrawExternalCaptureSettingsSection(EngineRenderingSettingsController& settings, const char* filterText)
{
	const auto& state = settings.GetState();
	const auto provider = state.StartupCaptureProvider;
	const bool bCaptureAvailable = state.bCaptureToolsInstalled || provider != ExternalCaptureProvider::None;
	constexpr const char* keywords = "pix nsight renderdoc capture attach startup";
	if (!bCaptureAvailable || !RenderingSettingsUi::BeginSettingsCategory(filterText, "GPU Capture", keywords))
	{
		return;
	}

	const auto label = ExternalCaptureProviderDisplayName(provider);
	if (ImGui::BeginCombo("Capture tool on startup", label.data()))
	{
		for (auto candidate : ExternalCaptureProviders)
		{
			if (ImGui::Selectable(ExternalCaptureProviderDisplayName(candidate).data(), candidate == provider))
			{
				settings.Set(&EngineRenderingSettingsState::StartupCaptureProvider, candidate);
			}
		}
		ImGui::EndCombo();
	}
}
