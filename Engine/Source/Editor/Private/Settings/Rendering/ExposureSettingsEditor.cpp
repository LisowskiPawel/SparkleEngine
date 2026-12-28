// Exposure controls: the renderer-wide exposure settings and a viewport's overrides of them.

#include "Settings/Rendering/ExposureSettingsEditor.h"

#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>

#include <optional>

namespace ExposureSettingsEditor
{
	static constexpr ComboOption ExposureModeOptions[] = {
		{"Manual", static_cast<int>(EngineExposureMode::Manual)},
		{"Automatic", static_cast<int>(EngineExposureMode::Automatic)},
	};

	struct ExposureFloatOverride final
	{
		const char* Label;
		const char* Variable;
		bool ViewportExposureOverrides::* Enabled;
		float EngineExposureSettings::* Value;
		float Speed;
		float Minimum;
		float Maximum;
		const char* Format;
		std::optional<EngineExposureMode> RequiredMode;
	};

	using enum EngineExposureMode;

	static constexpr ExposureFloatOverride FloatOverrides[] = {
		{"Manual (EV100)", "r.Exposure.ManualEV100", &ViewportExposureOverrides::bOverrideManualEv100, &EngineExposureSettings::ManualEv100, 0.05f, -16.0f, 24.0f, "%.2f", Manual},
		{"Compensation (EV)", "r.Exposure.Compensation", &ViewportExposureOverrides::bOverrideCompensation, &EngineExposureSettings::Compensation, 0.1f, -16.0f, 16.0f, "%.2f", std::nullopt},
		{"Target luminance", "r.Exposure.TargetLuminance", &ViewportExposureOverrides::bOverrideTargetLuminance, &EngineExposureSettings::TargetLuminance, 0.01f, 0.0001f, 16.0f, "%.4f", Automatic},
		{"Minimum (EV100)", "r.Exposure.MinEV100", &ViewportExposureOverrides::bOverrideMinimumEv100, &EngineExposureSettings::MinimumEv100, 0.05f, -16.0f, 24.0f, "%.2f", Automatic},
		{"Maximum (EV100)", "r.Exposure.MaxEV100", &ViewportExposureOverrides::bOverrideMaximumEv100, &EngineExposureSettings::MaximumEv100, 0.05f, -16.0f, 24.0f, "%.2f", Automatic},
		{"Adapt up (1/s)", "r.Exposure.AdaptationSpeedUp", &ViewportExposureOverrides::bOverrideAdaptationSpeedUp, &EngineExposureSettings::AdaptationSpeedUp, 0.1f, 0.0f, 100.0f, "%.3f", Automatic},
		{"Adapt down (1/s)",
			"r.Exposure.AdaptationSpeedDown",
			&ViewportExposureOverrides::bOverrideAdaptationSpeedDown,
			&EngineExposureSettings::AdaptationSpeedDown,
			0.1f,
			0.0f,
			100.0f,
			"%.3f",
			Automatic},
	};

	// Returns true on the frame the override is switched on.
	static bool DrawOverrideToggle(const char* label, bool& bEnabled)
	{
		const bool bChanged = ImGui::Checkbox("##Override", &bEnabled);
		ImGui::SetItemTooltip("Override renderer default for %s", label);
		ImGui::SameLine();
		return bChanged && bEnabled;
	}

	// Returns the mode in effect for the viewport: its override, or the renderer-wide value.
	static EngineExposureMode DrawModeOverride(ViewportExposureOverrides& exposure)
	{
		const auto rendererMode = static_cast<EngineExposureMode>(ReadConsoleVariableInt("r.Exposure.Mode"));
		ImGui::PushID("Mode");
		if (DrawOverrideToggle("Mode", exposure.bOverrideMode))
		{
			exposure.Values.Mode = rendererMode;
		}

		int mode = static_cast<int>(exposure.bOverrideMode ? exposure.Values.Mode : rendererMode);
		ImGui::BeginDisabled(!exposure.bOverrideMode);
		if (SelectOption("Mode", mode, ExposureModeOptions))
		{
			exposure.Values.Mode = static_cast<EngineExposureMode>(mode);
		}
		ImGui::EndDisabled();
		ImGui::PopID();
		return static_cast<EngineExposureMode>(mode);
	}

	static void DrawFloatOverride(const ExposureFloatOverride& property, ViewportExposureOverrides& exposure, EngineExposureMode mode)
	{
		bool& bOverride = exposure.*property.Enabled;
		float& value = exposure.Values.*property.Value;
		const float rendererValue = ReadConsoleVariableFloat(property.Variable);
		ImGui::PushID(property.Label);
		if (DrawOverrideToggle(property.Label, bOverride))
		{
			value = rendererValue;
		}

		const bool bModeApplies = !property.RequiredMode || mode == *property.RequiredMode;
		ImGui::BeginDisabled(!bOverride || !bModeApplies);
		float valueInEffect = bOverride ? value : rendererValue;
		if (ImGui::DragFloat(property.Label, &valueInEffect, property.Speed, property.Minimum, property.Maximum, property.Format, ImGuiSliderFlags_AlwaysClamp))
		{
			value = valueInEffect;
		}
		ImGui::EndDisabled();
		ImGui::PopID();
	}
}

void ExposureSettingsEditor::DrawSettings(ConsoleVariableControlRequest& edits)
{
	DrawConsoleVariableCombo("Exposure mode", "r.Exposure.Mode", ExposureModeOptions, edits);

	const bool bManual = ReadConsoleVariableInt("r.Exposure.Mode") == static_cast<int>(EngineExposureMode::Manual);
	ImGui::BeginDisabled(!bManual);
	DrawConsoleVariableFloat("Manual exposure (EV100)", "r.Exposure.ManualEV100", 0.1f, 1.0f, "%.2f", edits);
	ImGui::EndDisabled();

	DrawConsoleVariableFloat("Exposure compensation (EV)", "r.Exposure.Compensation", 0.1f, 1.0f, "%.2f", edits);
	DrawConsoleVariableFloat("Exposure target luminance", "r.Exposure.TargetLuminance", 0.01f, 0.1f, "%.4f", edits);
	DrawConsoleVariableFloat("Minimum exposure (EV100)", "r.Exposure.MinEV100", 0.1f, 1.0f, "%.2f", edits);
	DrawConsoleVariableFloat("Maximum exposure (EV100)", "r.Exposure.MaxEV100", 0.1f, 1.0f, "%.2f", edits);
	DrawConsoleVariableFloat("Adaptation up (1/s)", "r.Exposure.AdaptationSpeedUp", 0.1f, 1.0f, "%.3f", edits);
	DrawConsoleVariableFloat("Adaptation down (1/s)", "r.Exposure.AdaptationSpeedDown", 0.1f, 1.0f, "%.3f", edits);
}

void ExposureSettingsEditor::DrawOverrides(ViewportExposureOverrides& exposure)
{
	const EngineExposureMode modeInEffect = DrawModeOverride(exposure);
	for (const ExposureFloatOverride& property : FloatOverrides)
	{
		DrawFloatOverride(property, exposure, modeInEffect);
	}
}
