// Persistence of the console variables a user owns as settings, so they survive between sessions.

#include "PCH.h"

#include "Core/Public/Console/ConsoleVariableConfig.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <functional>
#include <map>

using SettingValues = std::map<std::string, std::string, std::less<>>;

static void ApplyConfigLine(std::string_view line)
{
	using enum Strings::SectionedTextLineKind;

	const Strings::SectionedTextLine field = Strings::ReadSectionedTextLine(line);
	if (field.Kind == Malformed)
	{
		const std::string_view text = Strings::TrimAsciiWhitespace(line);
		throw Diagnostics::Error("Expected name=value: " + std::string(text));
	}
	if (field.Kind != Field)
	{
		return;
	}

	// A name this build no longer saves is skipped, so a file written by another build still loads.
	ConsoleVariableBase* variable = ConsoleVariableBase::Find(field.Key);
	const bool bUserSetting = variable && variable->GetScope() == ConsoleVariableScope::UserSetting;
	if (!bUserSetting)
	{
		return;
	}

	if (const char* error = variable->CheckValue(field.Value))
	{
		throw Diagnostics::Error("Invalid " + std::string(field.Key) + ": " + error);
	}
	variable->AssignValue(field.Value);
}

void LoadConsoleVariableConfig(const std::filesystem::path& path)
{
	if (!std::filesystem::exists(path))
	{
		return;
	}

	const std::string document = Files::ReadFileText(path);
	try
	{
		for (const std::string_view line : Strings::Split(document, '\n'))
		{
			ApplyConfigLine(line);
		}
	}
	catch (const Diagnostics::Error& error)
	{
		const auto& nativePath = path.native();
		throw Diagnostics::Error(std::string(error.what()) + " in " + Strings::ToNarrow(nativePath));
	}
}

static SettingValues ReadSavedSettings(const std::filesystem::path& path)
{
	SettingValues settings;
	if (!std::filesystem::exists(path))
	{
		return settings;
	}

	const std::string document = Files::ReadFileText(path);
	for (const std::string_view line : Strings::Split(document, '\n'))
	{
		const Strings::SectionedTextLine field = Strings::ReadSectionedTextLine(line);
		if (field.Kind == Strings::SectionedTextLineKind::Field)
		{
			settings.insert_or_assign(std::string(field.Key), std::string(field.Value));
		}
	}
	return settings;
}

// A value equal to its default leaves the file, so a later build can still change that default (Unreal's config files do
// the same).
static void ApplyEdits(SettingValues& settings, std::span<const ConsoleVariableControlValue> edited)
{
	for (const ConsoleVariableControlValue& value : edited)
	{
		const ConsoleVariableBase* variable = ConsoleVariableBase::Find(value.Name);
		if (!variable || variable->GetScope() != ConsoleVariableScope::UserSetting)
		{
			continue;
		}

		if (value.Value == variable->GetDefaultValueAsString())
		{
			settings.erase(value.Name);
		}
		else
		{
			settings.insert_or_assign(value.Name, value.Value);
		}
	}
}

void SaveConsoleVariableConfig(const std::filesystem::path& path, std::span<const ConsoleVariableControlValue> edited)
{
	SettingValues settings = ReadSavedSettings(path);
	ApplyEdits(settings, edited);

	std::string document;
	for (const auto& [name, value] : settings)
	{
		document.append(name).append("=").append(value).append("\n");
	}

	std::filesystem::create_directories(path.parent_path());
	Files::WriteFileTextAtomic(path, document);
}
