// The user's saved preferences for the editor viewport's camera and exposure.

#include "Viewport/EditorViewportSettings.h"

#include "Assets/Public/Workspace/UserStatePaths.h"

#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <cmath>
#include <fstream>
#include <type_traits>
#include <system_error>

template <typename TState, typename TVisitor> static void VisitSettings(TState& state, TVisitor&& visit)
{
	visit("MoveSpeedMetersPerSecond", state.Navigation.MoveSpeedMetersPerSecond);
	visit("RotationSpeedDegreesPerPixel", state.Navigation.RotationSpeedDegreesPerPixel);
	visit("InvertY", state.Navigation.bInvertY);
	visit("ProjectionKind", state.ProjectionKind);
	visit("OrthographicHeightMeters", state.OrthographicHeightMeters);
	visit("OverrideExposureMode", state.Exposure.bOverrideMode);
	visit("ExposureMode", state.Exposure.Values.Mode);
	visit("OverrideManualEV100", state.Exposure.bOverrideManualEv100);
	visit("ManualEV100", state.Exposure.Values.ManualEv100);
	visit("OverrideExposureCompensation", state.Exposure.bOverrideCompensation);
	visit("ExposureCompensation", state.Exposure.Values.Compensation);
	visit("OverrideExposureTargetLuminance", state.Exposure.bOverrideTargetLuminance);
	visit("ExposureTargetLuminance", state.Exposure.Values.TargetLuminance);
	visit("OverrideMinimumEV100", state.Exposure.bOverrideMinimumEv100);
	visit("MinimumEV100", state.Exposure.Values.MinimumEv100);
	visit("OverrideMaximumEV100", state.Exposure.bOverrideMaximumEv100);
	visit("MaximumEV100", state.Exposure.Values.MaximumEv100);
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
	auto* const textBegin = text.data();
	const std::from_chars_result result = std::from_chars(textBegin, end, parsed);
	const bool bParseFailed = result.ec != std::errc{} || result.ptr != end;
	if (bParseFailed)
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
	using enum Strings::SectionedTextLineKind;

	bool bInSettingsSection = false;
	for (std::string line; std::getline(input, line);)
	{
		const Strings::SectionedTextLine parsed = Strings::ReadSectionedTextLine(line);
		const bool bKindMatches = parsed.Kind == Section;
		if (bKindMatches)
		{
			bInSettingsSection = parsed.Key == "[EditorViewport]";
		}
		else
		{
			const bool bSettingsField = bInSettingsSection && parsed.Kind == Field;
			if (bSettingsField)
			{
				VisitSettings(
					state,
					[&parsed](std::string_view fieldKey, auto& field)
					{
						const bool bKeyMatches = parsed.Key == fieldKey;
						if (bKeyMatches)
						{
							ParseSetting(parsed.Value, field);
						}
					});
			}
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
	m_path(Filesystem::GetUserStateRootPath() / "Settings" / "EditorViewport.ini")
{
	std::ifstream input(m_path);
	ReadViewportSettings(input, m_state);
}

void EditorViewportSettings::Apply(EditorViewportSettingsState state) noexcept
{
	const bool bStateMatches = m_state == state;
	if (bStateMatches)
	{
		return;
	}

	m_state = state;
	std::error_code errorCode;
	std::filesystem::create_directories(m_path.parent_path(), errorCode);

	const bool bHasErrorCode = static_cast<bool>(errorCode);
	if (!bHasErrorCode)
	{
		std::ofstream output(m_path, std::ios::trunc);
		WriteViewportSettings(output, m_state);
	}
}
