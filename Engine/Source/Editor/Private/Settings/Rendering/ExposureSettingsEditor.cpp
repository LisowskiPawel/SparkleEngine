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

	static constexpr ComboOption ExposureMeteringOptions[] = {
		{"Histogram", static_cast<int>(EngineExposureMeteringMethod::Histogram)},
		{"Downsample pyramid", static_cast<int>(EngineExposureMeteringMethod::DownsamplePyramid)},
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

	static constexpr ExposureFloatOverride FloatOverrides[] = {
		{"Manual exposure", "r.Exposure.Manual", &ViewportExposureOverrides::bOverrideManualExposure, &EngineExposureSettings::ManualExposure, 0.05f, 0.0f, 65536.0f, "%.4f", EngineExposureMode::Manual},
		{"Compensation (EV)", "r.Exposure.Compensation", &ViewportExposureOverrides::bOverrideCompensation, &EngineExposureSettings::Compensation, 0.1f, -16.0f, 16.0f, "%.2f", std::nullopt},
		{"Target luminance", "r.Exposure.TargetLuminance", &ViewportExposureOverrides::bOverrideTargetLuminance, &EngineExposureSettings::TargetLuminance, 0.01f, 0.0001f, 16.0f, "%.4f", EngineExposureMode::Automatic},
		{"Minimum exposure", "r.Exposure.Min", &ViewportExposureOverrides::bOverrideMinimum, &EngineExposureSettings::Minimum, 0.001f, 0.0f, 65536.0f, "%.6f", EngineExposureMode::Automatic},
		{"Maximum exposure", "r.Exposure.Max", &ViewportExposureOverrides::bOverrideMaximum, &EngineExposureSettings::Maximum, 1.0f, 0.0f, 65536.0f, "%.3f", EngineExposureMode::Automatic},
		{"Adapt rate up (1/s)", "r.Exposure.AdaptationSpeedUp", &ViewportExposureOverrides::bOverrideAdaptationSpeedUp, &EngineExposureSettings::AdaptationSpeedUp, 0.1f, 0.0f, 100.0f, "%.3f", EngineExposureMode::Automatic},
		{"Adapt rate down (1/s)", "r.Exposure.AdaptationSpeedDown", &ViewportExposureOverrides::bOverrideAdaptationSpeedDown, &EngineExposureSettings::AdaptationSpeedDown, 0.1f, 0.0f, 100.0f, "%.3f", EngineExposureMode::Automatic},
	};

	// Returns true on the frame the override is switched on.
	static bool DrawOverrideToggle(const char* label, bool& bEnabled)
	{
		const bool bChanged = ImGui::Checkbox("##Override", &bEnabled);
		ImGui::SetItemTooltip("Override renderer default for %s", label);
		ImGui::SameLine();
		return bChanged && bEnabled;
	}

	// Returns the option in effect for the viewport: its override, or the renderer-wide value.
	static int DrawOptionOverride(const char* label, const char* variable, std::span<const ComboOption> options, bool& bOverride, int value)
	{
		const int rendererValue = ReadConsoleVariableInt(variable);
		ImGui::PushID(label);
		if (DrawOverrideToggle(label, bOverride))
		{
			value = rendererValue;
		}

		ImGui::BeginDisabled(!bOverride);
		SelectOption(label, value, options);
		ImGui::EndDisabled();
		ImGui::PopID();
		return bOverride ? value : rendererValue;
	}

	static void DrawFloatOverride(const ExposureFloatOverride& property, ViewportExposureOverrides& exposure, EngineExposureMode mode)
	{
		bool& bOverride = exposure.*property.Enabled;
		float& value = exposure.Values.*property.Value;
		ImGui::PushID(property.Label);
		if (DrawOverrideToggle(property.Label, bOverride))
		{
			value = ReadConsoleVariableFloat(property.Variable);
		}

		const bool bModeApplies = !property.RequiredMode || mode == *property.RequiredMode;
		ImGui::BeginDisabled(!bOverride || !bModeApplies);
		ImGui::DragFloat(property.Label, &value, property.Speed, property.Minimum, property.Maximum, property.Format);
		ImGui::EndDisabled();
		ImGui::PopID();
	}
}

void ExposureSettingsEditor::DrawSettings(CVarControlRequest& edits)
{
	DrawConsoleVariableCombo("Exposure mode", "r.Exposure.Mode", ExposureModeOptions, edits);
	DrawConsoleVariableCombo("Exposure metering", "r.Exposure.MeteringMethod", ExposureMeteringOptions, edits);

	const bool bManual = ReadConsoleVariableInt("r.Exposure.Mode") == static_cast<int>(EngineExposureMode::Manual);
	ImGui::BeginDisabled(!bManual);
	DrawConsoleVariableFloat("Manual exposure", "r.Exposure.Manual", 0.1f, 1.0f, "%.4f", edits);
	ImGui::EndDisabled();

	DrawConsoleVariableFloat("Exposure compensation (EV)", "r.Exposure.Compensation", 0.1f, 1.0f, "%.2f", edits);
	DrawConsoleVariableFloat("Exposure target luminance", "r.Exposure.TargetLuminance", 0.01f, 0.1f, "%.4f", edits);
	DrawConsoleVariableFloat("Minimum exposure", "r.Exposure.Min", 0.0001f, 0.01f, "%.6f", edits);
	DrawConsoleVariableFloat("Maximum exposure", "r.Exposure.Max", 1.0f, 64.0f, "%.3f", edits);
	DrawConsoleVariableFloat("Adaptation up (1/s)", "r.Exposure.AdaptationSpeedUp", 0.1f, 1.0f, "%.3f", edits);
	DrawConsoleVariableFloat("Adaptation down (1/s)", "r.Exposure.AdaptationSpeedDown", 0.1f, 1.0f, "%.3f", edits);
}

void ExposureSettingsEditor::DrawOverrides(ViewportExposureOverrides& exposure)
{
	EngineExposureSettings& values = exposure.Values;

	const int modeValue = static_cast<int>(values.Mode);
	const int mode = DrawOptionOverride("Mode", "r.Exposure.Mode", ExposureModeOptions, exposure.bOverrideMode, modeValue);
	if (exposure.bOverrideMode)
	{
		values.Mode = static_cast<EngineExposureMode>(mode);
	}

	const int meteringValue = static_cast<int>(values.MeteringMethod);
	const int metering = DrawOptionOverride("Metering", "r.Exposure.MeteringMethod", ExposureMeteringOptions, exposure.bOverrideMeteringMethod, meteringValue);
	if (exposure.bOverrideMeteringMethod)
	{
		values.MeteringMethod = static_cast<EngineExposureMeteringMethod>(metering);
	}

	const EngineExposureMode modeInEffect = static_cast<EngineExposureMode>(mode);
	for (const ExposureFloatOverride& property : FloatOverrides)
	{
		DrawFloatOverride(property, exposure, modeInEffect);
	}
}
