// Exposure controls: the renderer-wide exposure settings and a viewport's overrides of them.

#include "Settings/Rendering/ExposureSettingsEditor.h"

#include "Renderer/Public/Viewport/ViewportExposure.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>

#include <optional>

namespace ExposureSettingsEditor
{
	static constexpr ComboOption ExposureModeOptions[] = {
		{"Manual", static_cast<int>(EngineExposureMode::Manual)},
		{"Automatic", static_cast<int>(EngineExposureMode::Automatic)},
	};

	struct ExposureControl final
	{
		const char* Label;
		const char* Variable;
		bool ViewportExposureOverrides::* Enabled;
		float EngineExposureSettings::* Value;
		float DragSpeed;
		const char* Format;
		std::optional<EngineExposureMode> RequiredMode;
		float Step = 0.1f;

		bool AppliesTo(EngineExposureMode mode) const noexcept
		{
			const bool bAppliesTo = !RequiredMode || *RequiredMode == mode;
			return bAppliesTo;
		}
	};

	using enum EngineExposureMode;

	static constexpr ExposureControl Controls[] = {
		{"Manual (EV100)", "r.Exposure.Manual.Ev100", &ViewportExposureOverrides::bOverrideManualEv100, &EngineExposureSettings::ManualEv100, 0.05f, "%.2f", Manual},
		{"Compensation (EV)", "r.Exposure.Compensation", &ViewportExposureOverrides::bOverrideCompensation, &EngineExposureSettings::Compensation, 0.1f, "%.2f", std::nullopt},
		{"Target luminance", "r.Exposure.Automatic.TargetLuminance", &ViewportExposureOverrides::bOverrideTargetLuminance, &EngineExposureSettings::TargetLuminance, 0.01f, "%.4f", Automatic, 0.01f},
		{"Minimum (EV100)", "r.Exposure.Automatic.MinEv100", &ViewportExposureOverrides::bOverrideMinimumEv100, &EngineExposureSettings::MinimumEv100, 0.05f, "%.2f", Automatic},
		{"Maximum (EV100)", "r.Exposure.Automatic.MaxEv100", &ViewportExposureOverrides::bOverrideMaximumEv100, &EngineExposureSettings::MaximumEv100, 0.05f, "%.2f", Automatic},
		{"Adapt up (1/s)", "r.Exposure.Automatic.AdaptationSpeedUp", &ViewportExposureOverrides::bOverrideAdaptationSpeedUp, &EngineExposureSettings::AdaptationSpeedUp, 0.1f, "%.3f", Automatic},
		{"Adapt down (1/s)",
			"r.Exposure.Automatic.AdaptationSpeedDown",
			&ViewportExposureOverrides::bOverrideAdaptationSpeedDown,
			&EngineExposureSettings::AdaptationSpeedDown,
			0.1f,
			"%.3f",
			Automatic},
	};

	// Returns true on the frame the override is switched on.
	static bool DrawOverrideToggle(const char* label, bool& bEnabled)
	{
		const bool bChanged = ImGui::Checkbox("##Override", &bEnabled);
		ImGui::SetItemTooltip("Override renderer default for %s", label);
		ImGui::SameLine();
		const bool bDrawOverrideToggle = bChanged && bEnabled;
		return bDrawOverrideToggle;
	}

	// Returns the mode in effect for the viewport: its override, or the renderer-wide value.
	static EngineExposureMode DrawModeOverride(ViewportExposureOverrides& exposure)
	{
		const auto modeValue = ReadConsoleVariableInt("r.Exposure.Mode");
		const auto rendererMode = static_cast<EngineExposureMode>(modeValue);
		ImGui::PushID("Mode");
		const bool bDrawOverrideToggle = DrawOverrideToggle("Mode", exposure.bOverrideMode);
		if (bDrawOverrideToggle)
		{
			exposure.Values.Mode = rendererMode;
		}

		int mode = static_cast<int>(exposure.bOverrideMode ? exposure.Values.Mode : rendererMode);
		ImGui::BeginDisabled(!exposure.bOverrideMode);
		const bool bSelectOption = SelectOption("Mode", mode, ExposureModeOptions);
		if (bSelectOption)
		{
			exposure.Values.Mode = static_cast<EngineExposureMode>(mode);
		}

		ImGui::EndDisabled();
		ImGui::PopID();
		auto drawModeOverride = static_cast<EngineExposureMode>(mode);
		return drawModeOverride;
	}

	static void DrawFloatOverride(const ExposureControl& property, ViewportExposureOverrides& exposure)
	{
		bool& bOverride = exposure.*property.Enabled;
		float& value = exposure.Values.*property.Value;
		const float rendererValue = ReadConsoleVariableFloat(property.Variable);
		ImGui::PushID(property.Label);
		const bool bDrawOverrideToggle = DrawOverrideToggle(property.Label, bOverride);
		if (bDrawOverrideToggle)
		{
			value = rendererValue;
		}

		ImGui::BeginDisabled(!bOverride);
		float valueInEffect = bOverride ? value : rendererValue;
		const bool bValueChanged = ImGui::DragFloat(property.Label, &valueInEffect, property.DragSpeed, 0.0f, 0.0f, property.Format);
		if (bValueChanged)
		{
			value = valueInEffect;
		}

		ImGui::EndDisabled();
		ImGui::PopID();
	}
}

void ExposureSettingsEditor::DrawSettings(ConsoleVariableControlRequest& edits)
{
	const auto selectedMode = DrawConsoleVariableCombo("Exposure mode", "r.Exposure.Mode", ExposureModeOptions, edits);
	const auto mode = static_cast<EngineExposureMode>(selectedMode);
	for (const ExposureControl& control : Controls)
	{
		const bool bAppliesTo = control.AppliesTo(mode);
		if (bAppliesTo)
		{
			DrawConsoleVariableFloat(control.Label, control.Variable, control.Step, control.Format, edits);
		}
	}
}

void ExposureSettingsEditor::DrawOverrides(ViewportExposureOverrides& exposure)
{
	const EngineExposureMode mode = DrawModeOverride(exposure);
	for (const ExposureControl& control : Controls)
	{
		const bool bAppliesTo = control.AppliesTo(mode);
		if (bAppliesTo)
		{
			DrawFloatOverride(control, exposure);
		}
	}
}
