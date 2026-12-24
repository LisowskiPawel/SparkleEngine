#include "Settings/Rendering/ExposureSettingsEditor.h"

#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <imgui.h>

#include <optional>

namespace ExposureSettingsEditor
{
	using Overrides = ViewportExposureOverrides;
	using Mode = EngineExposureMode;

	constexpr RenderingSettingsUi::ComboOption<EngineExposureMode> ExposureModeOptions[] = {
		{"Manual", EngineExposureMode::Manual},
		{"Automatic", EngineExposureMode::Automatic},
	};

	constexpr RenderingSettingsUi::ComboOption<EngineExposureMeteringMethod> ExposureMeteringOptions[] = {
		{"Histogram", EngineExposureMeteringMethod::Histogram},
		{"Downsample pyramid", EngineExposureMeteringMethod::DownsamplePyramid},
	};

	struct ExposureFloatOverride final
	{
		const char* Label;
		bool Overrides::* Enabled;
		float EngineExposureSettings::* Value;
		float Speed;
		float Minimum;
		float Maximum;
		const char* Format;
		std::optional<Mode> RequiredMode;
	};

	constexpr ExposureFloatOverride FloatOverrides[] = {
		{"Manual exposure", &Overrides::bOverrideManualExposure, &EngineExposureSettings::ManualExposure, 0.05f, 0.0f, 65536.0f, "%.4f", Mode::Manual},
		{"Compensation (EV)", &Overrides::bOverrideCompensation, &EngineExposureSettings::Compensation, 0.1f, -16.0f, 16.0f, "%.2f", std::nullopt},
		{"Target luminance", &Overrides::bOverrideTargetLuminance, &EngineExposureSettings::TargetLuminance, 0.01f, 0.0001f, 16.0f, "%.4f", Mode::Automatic},
		{"Minimum exposure", &Overrides::bOverrideMinimum, &EngineExposureSettings::Minimum, 0.001f, 0.0f, 65536.0f, "%.6f", Mode::Automatic},
		{"Maximum exposure", &Overrides::bOverrideMaximum, &EngineExposureSettings::Maximum, 1.0f, 0.0f, 65536.0f, "%.3f", Mode::Automatic},
		{"Adapt rate up (1/s)", &Overrides::bOverrideAdaptationSpeedUp, &EngineExposureSettings::AdaptationSpeedUp, 0.1f, 0.0f, 100.0f, "%.3f", Mode::Automatic},
		{"Adapt rate down (1/s)", &Overrides::bOverrideAdaptationSpeedDown, &EngineExposureSettings::AdaptationSpeedDown, 0.1f, 0.0f, 100.0f, "%.3f", Mode::Automatic},
	};

	bool DrawOverrideToggle(const char* label, bool& bEnabled)
	{
		const bool bChanged = ImGui::Checkbox("##Override", &bEnabled);
		ImGui::SetItemTooltip("Override renderer default for %s", label);
		ImGui::SameLine();
		return bChanged && bEnabled;
	}

	template <typename TEnum, std::size_t N> void DrawEnumOverride(const char* label, const RenderingSettingsUi::ComboOption<TEnum> (&options)[N], bool& bOverride, TEnum& value, TEnum rendererDefault)
	{
		ImGui::PushID(label);
		if (DrawOverrideToggle(label, bOverride))
		{
			value = rendererDefault;
		}
		ImGui::BeginDisabled(!bOverride);
		RenderingSettingsUi::SelectOption(label, value, options);
		ImGui::EndDisabled();
		ImGui::PopID();
	}

	void DrawFloatOverride(const ExposureFloatOverride& property, ViewportExposureOverrides& exposure, const EngineExposureSettings& defaults, EngineExposureMode mode)
	{
		bool& bOverride = exposure.*property.Enabled;
		float& value = exposure.Values.*property.Value;
		ImGui::PushID(property.Label);
		if (DrawOverrideToggle(property.Label, bOverride))
		{
			value = defaults.*property.Value;
		}

		const bool bModeApplies = !property.RequiredMode || mode == *property.RequiredMode;
		ImGui::BeginDisabled(!bOverride || !bModeApplies);
		ImGui::DragFloat(property.Label, &value, property.Speed, property.Minimum, property.Maximum, property.Format);
		ImGui::EndDisabled();
		ImGui::PopID();
	}
}

bool ExposureSettingsEditor::DrawSettings(EngineRenderingSettingsState& draft)
{
	using namespace RenderingSettingsUi;
	auto& exposure = draft.Exposure;
	bool bEdited = SelectOption("Exposure mode", exposure.Mode, ExposureModeOptions);
	bEdited |= SelectOption("Exposure metering", exposure.MeteringMethod, ExposureMeteringOptions);

	ImGui::BeginDisabled(exposure.Mode != EngineExposureMode::Manual);
	bEdited |= ImGui::InputFloat("Manual exposure", &exposure.ManualExposure, 0.1f, 1.0f, "%.4f");
	ImGui::EndDisabled();

	bEdited |= ImGui::InputFloat("Exposure compensation (EV)", &exposure.Compensation, 0.1f, 1.0f, "%.2f");
	bEdited |= ImGui::InputFloat("Exposure target luminance", &exposure.TargetLuminance, 0.01f, 0.1f, "%.4f");
	bEdited |= ImGui::InputFloat("Minimum exposure", &exposure.Minimum, 0.0001f, 0.01f, "%.6f");
	bEdited |= ImGui::InputFloat("Maximum exposure", &exposure.Maximum, 1.0f, 64.0f, "%.3f");
	bEdited |= ImGui::InputFloat("Adaptation up (1/s)", &exposure.AdaptationSpeedUp, 0.1f, 1.0f, "%.3f");
	bEdited |= ImGui::InputFloat("Adaptation down (1/s)", &exposure.AdaptationSpeedDown, 0.1f, 1.0f, "%.3f");
	return bEdited;
}

void ExposureSettingsEditor::DrawOverrides(ViewportExposureOverrides& exposure, const EngineExposureSettings& defaults)
{
	DrawEnumOverride("Mode", ExposureModeOptions, exposure.bOverrideMode, exposure.Values.Mode, defaults.Mode);
	DrawEnumOverride("Metering", ExposureMeteringOptions, exposure.bOverrideMeteringMethod, exposure.Values.MeteringMethod, defaults.MeteringMethod);

	const EngineExposureMode mode = exposure.bOverrideMode ? exposure.Values.Mode : defaults.Mode;
	for (const ExposureFloatOverride& property : FloatOverrides)
	{
		DrawFloatOverride(property, exposure, defaults, mode);
	}
}
