#include "PCH.h"
#include "RenderingSettings/EngineRenderingSettingsPersistence.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/ProductUserStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <sstream>
#include <utility>
#include <vector>

namespace EngineRenderingSettingsPersistence
{
	constexpr std::string_view SettingsSection = "/Script/SparkleRenderer.EngineRenderingSettings";

	static std::filesystem::path GetUserConfigPath()
	{
		return Filesystem::GetProductUserStatePaths().SettingsRoot / "EngineRendering.ini";
	}

	static std::string ReadConfigText(const std::filesystem::path& path)
	{
		std::string text;
		std::string failure;
		if (!Files::TryReadAllText(path, text, failure))
		{
			throw Diagnostics::Error(failure);
		}
		return text;
	}

	static bool IsSectionHeader(std::string_view line)
	{
		return line.starts_with('[') && line.ends_with(']');
	}

	static CVarControlEntry ParseAssignment(std::string_view line, const std::filesystem::path& path)
	{
		const std::size_t separator = line.find('=');
		if (separator == std::string_view::npos)
		{
			throw Diagnostics::Error("Expected a key=value setting in " + path.string() + ": " + std::string(line));
		}
		return {Strings::TrimCopy(line.substr(0, separator)), Strings::TrimCopy(line.substr(separator + 1))};
	}

	static std::vector<CVarControlEntry> ParseAssignments(const std::string& text, const std::filesystem::path& path)
	{
		std::istringstream input(text);
		std::vector<CVarControlEntry> assignments;
		bool bInTargetSection = false;
		for (std::string line; std::getline(input, line);)
		{
			const std::string trimmed = Strings::TrimCopy(line);
			const bool bComment = trimmed.starts_with(';') || trimmed.starts_with('#');
			if (trimmed.empty() || bComment)
			{
				continue;
			}
			if (IsSectionHeader(trimmed))
			{
				bInTargetSection = trimmed.substr(1, trimmed.size() - 2) == SettingsSection;
				continue;
			}
			if (bInTargetSection)
			{
				assignments.push_back(ParseAssignment(trimmed, path));
			}
		}
		return assignments;
	}

	static void ApplyFile(const std::filesystem::path& path)
	{
		const std::string text = ReadConfigText(path);
		const auto assignments = ParseAssignments(text, path);
		try
		{
			EngineRenderingConfig::Apply(assignments);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::string(error.what()) + " in " + path.string());
		}
	}

	static std::vector<std::string> SerializeSettingsSection(const EngineRenderingSettingsState& state)
	{
		std::vector<std::string> lines;
		lines.emplace_back("[" + std::string(SettingsSection) + "]");
		for (const auto& entry : EngineRenderingConfig::Encode(state))
		{
			lines.push_back(entry.Name + "=" + entry.Value);
		}
		return lines;
	}

	static std::vector<std::string> ReadConfigLines(const std::filesystem::path& path)
	{
		std::vector<std::string> lines;
		std::error_code error;
		if (!std::filesystem::exists(path, error) && !error)
		{
			return lines;
		}
		std::string text = ReadConfigText(path);
		std::istringstream input(std::move(text));
		for (std::string line; std::getline(input, line);)
		{
			lines.push_back(std::move(line));
		}
		return lines;
	}

	static std::pair<std::size_t, std::size_t> FindSettingsSection(const std::vector<std::string>& lines)
	{
		const std::string sectionHeader = "[" + std::string(SettingsSection) + "]";
		for (std::size_t begin = 0; begin < lines.size(); ++begin)
		{
			const std::string trimmed = Strings::TrimCopy(lines[begin]);
			if (trimmed != sectionHeader)
			{
				continue;
			}
			std::size_t end = begin + 1;
			while (end < lines.size())
			{
				const std::string nextLine = Strings::TrimCopy(lines[end]);
				if (IsSectionHeader(nextLine))
				{
					break;
				}
				++end;
			}
			return {begin, end};
		}
		return {lines.size(), lines.size()};
	}

	static void ReplaceSettingsSection(std::vector<std::string>& lines, const std::vector<std::string>& section)
	{
		const auto [begin, end] = FindSettingsSection(lines);
		if (begin < lines.size())
		{
			const auto firstLine = lines.begin() + static_cast<std::ptrdiff_t>(begin);
			const auto lastLine = lines.begin() + static_cast<std::ptrdiff_t>(end);
			const auto insertion = lines.erase(firstLine, lastLine);
			lines.insert(insertion, section.begin(), section.end());
			return;
		}
		if (!lines.empty() && !Strings::TrimCopy(lines.back()).empty())
		{
			lines.emplace_back();
		}
		lines.insert(lines.end(), section.begin(), section.end());
	}

	static void PublishConfigLines(const std::filesystem::path& path, const std::vector<std::string>& lines)
	{
		std::string output;
		for (const std::string& line : lines)
		{
			output += line;
			output += '\n';
		}
		std::string failure;
		if (!Files::TryWriteAllTextAtomic(path, output, failure))
		{
			throw Diagnostics::Error(failure);
		}
	}
}

void EngineRenderingSettingsPersistence::Apply()
{
	ApplyFile(Filesystem::GetEnginePath() / "Config" / "DefaultEngine.ini");
	const auto userPath = GetUserConfigPath();
	std::error_code error;
	if (std::filesystem::exists(userPath, error) || error)
	{
		ApplyFile(userPath);
	}
}

void EngineRenderingSettingsPersistence::Write(const EngineRenderingSettingsState& state)
{
	const std::filesystem::path path = GetUserConfigPath();
	std::vector<std::string> lines = ReadConfigLines(path);
	const std::vector<std::string> section = SerializeSettingsSection(state);
	ReplaceSettingsSection(lines, section);
	PublishConfigLines(path, lines);
}
