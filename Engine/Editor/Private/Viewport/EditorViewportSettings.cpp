#include "Viewport/EditorViewportSettings.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"

#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <cmath>
#include <fstream>
#include <type_traits>
#include <system_error>
#include <utility>

template <typename TState, typename TVisitor> static void VisitSettings(TState& state, TVisitor&& visit)
{
	visit("MoveSpeedMetersPerSecond", state.Navigation.MoveSpeedMetersPerSecond);
	visit("RotationSpeedDegreesPerPixel", state.Navigation.RotationSpeedDegreesPerPixel);
	visit("InvertY", state.Navigation.bInvertY);
	visit("ProjectionKind", state.ProjectionKind);
	visit("OrthographicHeightMeters", state.OrthographicHeightMeters);
	visit("OverrideExposureMode", state.Exposure.bOverrideMode);
	visit("ExposureMode", state.Exposure.Values.Mode);
	visit("OverrideExposureMeteringMethod", state.Exposure.bOverrideMeteringMethod);
	visit("ExposureMeteringMethod", state.Exposure.Values.MeteringMethod);
	visit("OverrideManualExposure", state.Exposure.bOverrideManualExposure);
	visit("ManualExposure", state.Exposure.Values.ManualExposure);
	visit("OverrideExposureCompensation", state.Exposure.bOverrideCompensation);
	visit("ExposureCompensation", state.Exposure.Values.Compensation);
	visit("OverrideExposureTargetLuminance", state.Exposure.bOverrideTargetLuminance);
	visit("ExposureTargetLuminance", state.Exposure.Values.TargetLuminance);
	visit("OverrideExposureMinimum", state.Exposure.bOverrideMinimum);
	visit("ExposureMinimum", state.Exposure.Values.Minimum);
	visit("OverrideExposureMaximum", state.Exposure.bOverrideMaximum);
	visit("ExposureMaximum", state.Exposure.Values.Maximum);
	visit("OverrideExposureAdaptationSpeedUp", state.Exposure.bOverrideAdaptationSpeedUp);
	visit("ExposureAdaptationSpeedUp", state.Exposure.Values.AdaptationSpeedUp);
	visit("OverrideExposureAdaptationSpeedDown", state.Exposure.bOverrideAdaptationSpeedDown);
	visit("ExposureAdaptationSpeedDown", state.Exposure.Values.AdaptationSpeedDown);
}

template <typename TValue> static void ParseSetting(std::string_view text, TValue& value) noexcept
{
	using Scalar = std::conditional_t<std::is_same_v<TValue, float>, float, int>;
	Scalar parsed{};
	const char* end = text.data() + text.size();
	const auto result = std::from_chars(text.data(), end, parsed);
	if (result.ec != std::errc{} || result.ptr != end)
	{
		return;
	}

	const bool bValid = std::is_same_v<TValue, float> ? std::isfinite(parsed) : (parsed == 0 || parsed == 1);
	if (bValid)
	{
		value = static_cast<TValue>(parsed);
	}
}

static void ReadViewportSettings(std::istream& input, EditorViewportSettingsState& state)
{
	bool bInSettingsSection = false;
	for (std::string line; std::getline(input, line);)
	{
		const auto parsed = Strings::ReadSectionedTextLine(line);
		if (parsed.Kind == Strings::SectionedTextLineKind::Section)
		{
			bInSettingsSection = parsed.Key == "[EditorViewport]";
		}
		else if (bInSettingsSection && parsed.Kind == Strings::SectionedTextLineKind::Field)
		{
			VisitSettings(
				state,
				[&parsed](std::string_view fieldKey, auto& field)
				{
					if (parsed.Key == fieldKey)
					{
						ParseSetting(parsed.Value, field);
					}
				});
		}
	}
}

static void WriteViewportSettings(std::ostream& output, const EditorViewportSettingsState& state)
{
	output << "[EditorViewport]\n";

	VisitSettings(
		state,
		[&output](std::string_view key, const auto& value)
		{
			using Value = std::remove_cvref_t<decltype(value)>;
			using Scalar = std::conditional_t<std::is_same_v<Value, float>, float, int>;
			output << key << '=' << static_cast<Scalar>(value) << '\n';
		});
}

EditorViewportSettings::EditorViewportSettings() :
	EditorViewportSettings(Filesystem::GetProductUserStatePaths().SettingsRoot / "EditorViewport.ini")
{
}

EditorViewportSettings::EditorViewportSettings(std::filesystem::path path) :
	m_path(std::move(path))
{
	std::ifstream input(m_path);
	ReadViewportSettings(input, m_state);
}

void EditorViewportSettings::Apply(EditorViewportSettingsState state) noexcept
{
	if (m_state == state)
	{
		return;
	}

	m_state = state;
	std::error_code errorCode;
	std::filesystem::create_directories(m_path.parent_path(), errorCode);
	if (!errorCode)
	{
		std::ofstream output(m_path, std::ios::trunc);
		WriteViewportSettings(output, m_state);
	}
}
