#include "PCH.h"

#include "Viewport/EditorViewportSettingsSerialization.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Viewport/EditorViewportSettings.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <istream>
#include <ostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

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

	static void ParseValue(std::string_view text, float& value) noexcept
	{
		float parsed{};
		const char* end = text.data() + text.size();
		const auto result = std::from_chars(text.data(), end, parsed);
		const bool bComplete = result.ec == std::errc{} && result.ptr == end;
		if (bComplete && std::isfinite(parsed))
		{
			value = parsed;
		}
	}

	static std::optional<int> ReadSettingInteger(std::string_view text) noexcept
	{
		int parsed{};
		const char* end = text.data() + text.size();
		const auto result = std::from_chars(text.data(), end, parsed);
		if (result.ec != std::errc{} || result.ptr != end)
		{
			return std::nullopt;
		}
		return parsed;
	}

	static void ParseValue(std::string_view text, bool& bValue) noexcept
	{
		const auto parsed = ReadSettingInteger(text);
		if (parsed == 0 || parsed == 1)
		{
			bValue = *parsed == 1;
		}
	}

	static std::optional<std::uint8_t> ReadSettingEnum(std::string_view text) noexcept
	{
		const auto parsed = ReadSettingInteger(text);
		if (!parsed || !std::in_range<std::uint8_t>(*parsed))
		{
			return std::nullopt;
		}
		return static_cast<std::uint8_t>(*parsed);
	}

	static void ParseValue(std::string_view text, CameraProjectionKind& value) noexcept
	{
		if (const auto parsed = ReadSettingEnum(text))
		{
			value = static_cast<CameraProjectionKind>(*parsed);
		}
	}

	static void ParseValue(std::string_view text, EngineExposureMode& value) noexcept
	{
		if (const auto parsed = ReadSettingEnum(text))
		{
			value = static_cast<EngineExposureMode>(*parsed);
		}
	}

	static void ParseValue(std::string_view text, EngineExposureMeteringMethod& value) noexcept
	{
		if (const auto parsed = ReadSettingEnum(text))
		{
			value = static_cast<EngineExposureMeteringMethod>(*parsed);
		}
	}

	static void ApplySetting(std::string_view key, std::string_view value, EditorViewportSettingsState& state) noexcept
	{
		const auto trimmed = Strings::TrimAsciiWhitespace(value);
		if (trimmed.empty())
		{
			return;
		}
		VisitSettings(
		    state,
		    [key, trimmed](std::string_view fieldKey, auto& field)
		    {
			    if (key == fieldKey)
			    {
				    ParseValue(trimmed, field);
			    }
		    });
	}
}

void EditorViewportSettingsSerialization::Read(std::istream& input, EditorViewportSettingsState& state)
{
	bool bInSettingsSection = false;
	for (std::string line; std::getline(input, line);)
	{
		const std::string trimmed = Strings::TrimCopy(line);
		if (trimmed.empty() || trimmed.starts_with(';') || trimmed.starts_with('#'))
		{
			continue;
		}
		if (trimmed.starts_with('[') && trimmed.ends_with(']'))
		{
			bInSettingsSection = trimmed == "[EditorViewport]";
			continue;
		}
		if (!bInSettingsSection)
		{
			continue;
		}
		const std::size_t separator = trimmed.find('=');
		if (separator != std::string::npos)
		{
			const std::string_view setting(trimmed);
			const std::string_view key = setting.substr(0, separator);
			const std::string_view value = setting.substr(separator + 1);
			ApplySetting(key, value, state);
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
