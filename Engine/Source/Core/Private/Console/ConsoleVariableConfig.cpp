// Reads and writes the user-setting console variables as name=value text.

#include "PCH.h"

#include "Core/Public/Console/ConsoleVariableConfig.h"

#include "Core/Public/Console/CVar.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

static void ApplyConfigLine(std::string_view line)
{
	const Strings::SectionedTextLine field = Strings::ReadSectionedTextLine(line);
	if (field.Kind == Strings::SectionedTextLineKind::Malformed)
	{
		const std::string_view text = Strings::TrimAsciiWhitespace(line);
		throw Diagnostics::Error("Expected name=value: " + std::string(text));
	}
	if (field.Kind != Strings::SectionedTextLineKind::Field)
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
		throw Diagnostics::Error(std::string(error.what()) + " in " + Strings::ToNarrow(path.native()));
	}
}

void SaveConsoleVariableConfig(const std::filesystem::path& path)
{
	std::string document;
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		if (variable->GetScope() == ConsoleVariableScope::UserSetting)
		{
			document.append(variable->GetName()).append("=").append(variable->GetValueAsString()).append("\n");
		}
	}

	std::filesystem::create_directories(path.parent_path());
	Files::WriteFileTextAtomic(path, document);
}
