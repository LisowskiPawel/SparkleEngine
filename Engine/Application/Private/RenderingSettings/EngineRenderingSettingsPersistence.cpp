#include "RenderingSettings/EngineRenderingSettingsPersistence.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <optional>
#include <sstream>
#include <utility>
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

	static bool IsSection(std::string_view line)
	{
		return line.starts_with('[') && line.ends_with(']');
	}

	static std::vector<CVarControlEntry> ReadAssignments(std::string text, const std::filesystem::path& path)
	{
		std::vector<CVarControlEntry> assignments;
		std::istringstream input(std::move(text));
		bool bInSection = false;
		for (std::string line; std::getline(input, line);)
		{
			const auto trimmed = Strings::TrimAsciiWhitespace(line);
			if (IsSection(trimmed))
			{
				bInSection = trimmed == Section;
				continue;
			}
			const bool bComment = trimmed.starts_with(';') || trimmed.starts_with('#');
			const bool bIgnored = trimmed.empty() || bComment;
			if (!bInSection || bIgnored)
			{
				continue;
			}

			const auto separator = trimmed.find('=');
			if (separator == std::string::npos)
			{
				throw Diagnostics::Error("Expected key=value in " + path.string() + ": " + std::string(trimmed));
			}
			const std::string_view assignment = trimmed;
			const auto name = Strings::TrimAsciiWhitespace(assignment.substr(0, separator));
			const auto value = Strings::TrimAsciiWhitespace(assignment.substr(separator + 1));
			assignments.push_back({std::string(name), std::string(value)});
		}
		return assignments;
	}

	static void ApplyConfig(const std::filesystem::path& path, bool bRequired)
	{
		auto text = ReadConfig(path, bRequired);
		if (!text)
		{
			return;
		}

		const auto assignments = ReadAssignments(std::move(*text), path);
		try
		{
			EngineRenderingConfig::Apply(assignments);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::string(error.what()) + " in " + path.string());
		}
	}

	static std::string PreserveOtherSections(std::string text)
	{
		std::istringstream input(std::move(text));
		std::string output;
		bool bRenderingSection = false;
		for (std::string line; std::getline(input, line);)
		{
			const auto trimmed = Strings::TrimAsciiWhitespace(line);
			if (IsSection(trimmed))
			{
				bRenderingSection = trimmed == Section;
			}
			if (!bRenderingSection)
			{
				output += line + '\n';
			}
		}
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
