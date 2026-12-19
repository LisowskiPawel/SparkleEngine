#include "Settings/Rendering/ExposureSettingsEditor.h"

#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <imgui.h>

#include <optional>

namespace ExposureSettingsEditor
{
	using Overrides = ViewportExposureOverrides;
	using Defaults = EngineRenderingSettingsState;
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
		float Overrides::* Value;
		float Defaults::* DefaultValue;
		float Speed;
		float Minimum;
		float Maximum;
		const char* Format;
		std::optional<Mode> RequiredMode;
	};

	constexpr ExposureFloatOverride FloatOverrides[] = {
	    {"Manual exposure", &Overrides::bOverrideManualExposure, &Overrides::ManualExposure, &Defaults::ManualExposure, 0.05f, 0.0f, 65536.0f, "%.4f", Mode::Manual},
	    {"Compensation (EV)", &Overrides::bOverrideCompensation, &Overrides::Compensation, &Defaults::ExposureCompensation, 0.1f, -16.0f, 16.0f, "%.2f", std::nullopt},
	    {"Target luminance", &Overrides::bOverrideTargetLuminance, &Overrides::TargetLuminance, &Defaults::ExposureTargetLuminance, 0.01f, 0.0001f, 16.0f, "%.4f", Mode::Automatic},
	    {"Minimum exposure", &Overrides::bOverrideMinimum, &Overrides::Minimum, &Defaults::ExposureMin, 0.001f, 0.0f, 65536.0f, "%.6f", Mode::Automatic},
	    {"Maximum exposure", &Overrides::bOverrideMaximum, &Overrides::Maximum, &Defaults::ExposureMax, 1.0f, 0.0f, 65536.0f, "%.3f", Mode::Automatic},
	    {"Adapt rate up (1/s)", &Overrides::bOverrideAdaptationSpeedUp, &Overrides::AdaptationSpeedUp, &Defaults::ExposureAdaptationSpeedUp, 0.1f, 0.0f, 100.0f, "%.3f", Mode::Automatic},
	    {"Adapt rate down (1/s)", &Overrides::bOverrideAdaptationSpeedDown, &Overrides::AdaptationSpeedDown, &Defaults::ExposureAdaptationSpeedDown, 0.1f, 0.0f, 100.0f, "%.3f", Mode::Automatic},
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

	void DrawFloatOverride(const ExposureFloatOverride& property, ViewportExposureOverrides& exposure, const EngineRenderingSettingsState& defaults, EngineExposureMode mode)
	{
		bool& bOverride = exposure.*property.Enabled;
		float& value = exposure.*property.Value;
		ImGui::PushID(property.Label);
		if (DrawOverrideToggle(property.Label, bOverride))
		{
			value = defaults.*property.DefaultValue;
		}

		const bool bModeApplies = !property.RequiredMode || mode == *property.RequiredMode;
		ImGui::BeginDisabled(!bOverride || !bModeApplies);
		ImGui::DragFloat(property.Label, &value, property.Speed, property.Minimum, property.Maximum, property.Format);
		ImGui::EndDisabled();
		ImGui::PopID();
	}
}

void ExposureSettingsEditor::DrawSettings(EngineRenderingSettingsController& settings)
{
	using State = EngineRenderingSettingsState;
	using namespace RenderingSettingsUi;
	DrawOption("Exposure mode", settings, &State::ExposureMode, ExposureModeOptions);
	DrawOption("Exposure metering", settings, &State::ExposureMeteringMethod, ExposureMeteringOptions);

	ImGui::BeginDisabled(settings.GetState().ExposureMode != EngineExposureMode::Manual);
	DrawFloat("Manual exposure", settings, &State::ManualExposure, 0.1f, 1.0f, "%.4f");
	ImGui::EndDisabled();

	DrawFloat("Exposure compensation (EV)", settings, &State::ExposureCompensation, 0.1f, 1.0f, "%.2f");
	DrawFloat("Exposure target luminance", settings, &State::ExposureTargetLuminance, 0.01f, 0.1f, "%.4f");
	DrawFloat("Minimum exposure", settings, &State::ExposureMin, 0.0001f, 0.01f, "%.6f");
	DrawFloat("Maximum exposure", settings, &State::ExposureMax, 1.0f, 64.0f, "%.3f");
	DrawFloat("Adaptation up (1/s)", settings, &State::ExposureAdaptationSpeedUp, 0.1f, 1.0f, "%.3f");
	DrawFloat("Adaptation down (1/s)", settings, &State::ExposureAdaptationSpeedDown, 0.1f, 1.0f, "%.3f");
}

void ExposureSettingsEditor::DrawOverrides(ViewportExposureOverrides& exposure, const EngineRenderingSettingsState& defaults)
{
	DrawEnumOverride("Mode", ExposureModeOptions, exposure.bOverrideMode, exposure.Mode, defaults.ExposureMode);
	DrawEnumOverride("Metering", ExposureMeteringOptions, exposure.bOverrideMeteringMethod, exposure.MeteringMethod, defaults.ExposureMeteringMethod);

	const EngineExposureMode mode = exposure.bOverrideMode ? exposure.Mode : defaults.ExposureMode;
	for (const ExposureFloatOverride& property : FloatOverrides)
	{
		DrawFloatOverride(property, exposure, defaults, mode);
	}
}
