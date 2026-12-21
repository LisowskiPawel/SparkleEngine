#include "RenderingSettings/EngineRenderingSettingsPersistence.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <optional>
#include <vector>

namespace EngineRenderingSettingsPersistence
{
	static constexpr std::string_view Section = "[/Script/SparkleRenderer.EngineRenderingSettings]";

	static std::filesystem::path GetUserConfigPath()
	{
		return Filesystem::GetProductUserStatePaths().SettingsRoot / "EngineRendering.ini";
	}

	static std::optional<std::string> ReadConfig(const std::filesystem::path& path, bool bRequired)
	{
		if (!bRequired)
		{
			std::error_code error;
			const bool bExists = std::filesystem::exists(path, error);
			if (!bExists && !error)
			{
				return std::nullopt;
			}
		}

		std::string text;
		std::string failure;
		if (!Files::TryReadAllText(path, text, failure))
		{
			throw Diagnostics::Error(failure);
		}
		return text;
	}

	static void ReadConfigLines(std::string_view text, auto visit)
	{
		bool bInSection = false;
		while (!text.empty())
		{
			const auto newline = text.find('\n');
			const auto line = text.substr(0, newline);
			const auto field = Strings::ReadSectionedTextLine(line);
			if (field.Kind == Strings::SectionedTextLineKind::Section)
			{
				bInSection = field.Key == Section;
			}
			visit(line, field, bInSection);
			text = newline == std::string_view::npos ? std::string_view{} : text.substr(newline + 1);
		}
	}

	static void ApplyConfig(const std::filesystem::path& path, bool bRequired)
	{
		const auto text = ReadConfig(path, bRequired);
		if (!text)
		{
			return;
		}

		try
		{
			std::vector<CVarControlEntry> assignments;
			ReadConfigLines(*text, [&assignments](std::string_view line, const Strings::SectionedTextLine& field, bool bInSection)
			{
				using enum Strings::SectionedTextLineKind;
				if (bInSection && field.Kind == Malformed)
				{
					throw Diagnostics::Error("Expected key=value: " + std::string(Strings::TrimAsciiWhitespace(line)));
				}
				if (bInSection && field.Kind == Field)
				{
					assignments.push_back({std::string(field.Key), std::string(field.Value)});
				}
			});
			EngineRenderingConfig::Apply(assignments);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::string(error.what()) + " in " + path.string());
		}
	}

	static std::string PreserveOtherSections(std::string_view text)
	{
		std::string output;
		ReadConfigLines(text, [&output](std::string_view line, const Strings::SectionedTextLine&, bool bInSection)
		{
			if (!bInSection)
			{
				output.append(line).push_back('\n');
			}
		});
		return output;
	}
}

void EngineRenderingSettingsPersistence::Apply()
{
	ApplyConfig(Filesystem::GetEnginePath() / "Config" / "DefaultEngine.ini", true);
	ApplyConfig(GetUserConfigPath(), false);
}

void EngineRenderingSettingsPersistence::Write(const EngineRenderingSettingsState& state)
{
	const auto path = GetUserConfigPath();
	std::string output = PreserveOtherSections(ReadConfig(path, false).value_or(""));
	output += Section;
	output += '\n';
	for (const auto& entry : EngineRenderingConfig::Encode(state))
	{
		output += entry.Name + "=" + entry.Value + "\n";
	}

	std::string failure;
	if (!Files::TryWriteAllTextAtomic(path, output, failure))
	{
		throw Diagnostics::Error(failure);
	}
}
