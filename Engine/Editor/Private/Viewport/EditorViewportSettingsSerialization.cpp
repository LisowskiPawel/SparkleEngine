#include "Viewport/EditorViewportSettingsSerialization.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Viewport/EditorViewportSettings.h"

#include <charconv>
#include <cmath>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>

namespace EditorViewportSettingsSerialization
{
	template <typename TState, typename TVisitor> static void VisitSettings(TState& state, TVisitor&& visit)
	{
		visit("MoveSpeedMetersPerSecond", state.Navigation.MoveSpeedMetersPerSecond);
		visit("RotationSpeedDegreesPerPixel", state.Navigation.RotationSpeedDegreesPerPixel);
		visit("InvertY", state.Navigation.bInvertY);
		visit("ProjectionKind", state.ProjectionKind);
		visit("OrthographicHeightMeters", state.OrthographicHeightMeters);
		visit("OverrideExposureMode", state.Exposure.bOverrideMode);
		visit("ExposureMode", state.Exposure.Mode);
		visit("OverrideExposureMeteringMethod", state.Exposure.bOverrideMeteringMethod);
		visit("ExposureMeteringMethod", state.Exposure.MeteringMethod);
		visit("OverrideManualExposure", state.Exposure.bOverrideManualExposure);
		visit("ManualExposure", state.Exposure.ManualExposure);
		visit("OverrideExposureCompensation", state.Exposure.bOverrideCompensation);
		visit("ExposureCompensation", state.Exposure.Compensation);
		visit("OverrideExposureTargetLuminance", state.Exposure.bOverrideTargetLuminance);
		visit("ExposureTargetLuminance", state.Exposure.TargetLuminance);
		visit("OverrideExposureMinimum", state.Exposure.bOverrideMinimum);
		visit("ExposureMinimum", state.Exposure.Minimum);
		visit("OverrideExposureMaximum", state.Exposure.bOverrideMaximum);
		visit("ExposureMaximum", state.Exposure.Maximum);
		visit("OverrideExposureAdaptationSpeedUp", state.Exposure.bOverrideAdaptationSpeedUp);
		visit("ExposureAdaptationSpeedUp", state.Exposure.AdaptationSpeedUp);
		visit("OverrideExposureAdaptationSpeedDown", state.Exposure.bOverrideAdaptationSpeedDown);
		visit("ExposureAdaptationSpeedDown", state.Exposure.AdaptationSpeedDown);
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

		if constexpr (std::is_same_v<TValue, float>)
		{
			if (std::isfinite(parsed))
			{
				value = parsed;
			}
		}
		else if (parsed == 0 || parsed == 1)
		{
			// The persisted bool, projection and exposure choices all have two values.
			value = static_cast<TValue>(parsed);
		}
	}
}

void EditorViewportSettingsSerialization::Read(std::istream& input, EditorViewportSettingsState& state)
{
	bool bInSettingsSection = false;
	for (std::string line; std::getline(input, line);)
	{
		const std::string_view trimmed = Strings::TrimAsciiWhitespace(line);
		if (trimmed.starts_with('[') && trimmed.ends_with(']'))
		{
			bInSettingsSection = trimmed == "[EditorViewport]";
			continue;
		}

		const bool bComment = trimmed.starts_with(';') || trimmed.starts_with('#');
		std::string_view key;
		std::string_view value;
		const bool bSetting = bInSettingsSection && !bComment;
		if (bSetting && Strings::TrySplitKeyValue(trimmed, '=', key, value))
		{
			VisitSettings(
			    state,
			    [key, value](std::string_view fieldKey, auto& field)
			    {
				    if (key == fieldKey)
				    {
					    ParseSetting(value, field);
				    }
			    });
		}
	}
}

void EditorViewportSettingsSerialization::Write(std::ostream& output, const EditorViewportSettingsState& state)
{
	output << "[EditorViewport]\n";

	VisitSettings(
	    state,
	    [&output](std::string_view key, const auto& value)
	    {
		    output << key << '=';
		    using Value = std::remove_cvref_t<decltype(value)>;
		    if constexpr (std::is_same_v<Value, bool> || std::is_enum_v<Value>)
		    {
			    output << static_cast<int>(value);
		    }
		    else
		    {
			    output << value;
		    }
		    output << '\n';
	    });
}
