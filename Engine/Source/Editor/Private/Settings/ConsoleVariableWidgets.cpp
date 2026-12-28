// Editor controls bound to console variables: each shows a variable's current value and records the user's change to it.

#include "Settings/ConsoleVariableWidgets.h"

#include "Core/Public/Console/ConsoleVariable.h"

#include <imgui.h>

#include <algorithm>
#include <charconv>
#include <string>

// Incidental reads are safe on the editor thread; edits are sequenced through the set request.
static std::string ReadConsoleVariableText(const char* name)
{
	const ConsoleVariableBase* variable = ConsoleVariableBase::Find(name);
	const auto consoleVariableText = variable ? variable->GetValueAsString() : std::string{};
	return consoleVariableText;
}

bool ReadConsoleVariableBool(const char* name)
{
	const bool bConsoleVariableBool = ReadConsoleVariableText(name) == "true";
	return bConsoleVariableBool;
}

int ReadConsoleVariableInt(const char* name)
{
	const std::string text = ReadConsoleVariableText(name);
	int value = 0;
	auto* const textBegin = text.data();
	std::from_chars(textBegin, text.data() + text.size(), value);
	return value;
}

float ReadConsoleVariableFloat(const char* name)
{
	const std::string text = ReadConsoleVariableText(name);
	float value = 0.0f;
	auto* const textBegin = text.data();
	std::from_chars(textBegin, text.data() + text.size(), value);
	return value;
}

bool SelectOption(const char* label, int& value, std::span<const ComboOption> options)
{
	const auto current = std::ranges::find(options, value, &ComboOption::Value);
	const char* preview = current != options.end() ? current->Label : "";
	const bool bComboOpen = ImGui::BeginCombo(label, preview);
	if (!bComboOpen)
	{
		return false;
	}

	bool bChanged = false;
	for (const ComboOption& option : options)
	{
		const bool bSelected = option.Value == value;
		const bool bSelectionChanged = ImGui::Selectable(option.Label, bSelected) && !bSelected;
		if (bSelectionChanged)
		{
			value = option.Value;
			bChanged = true;
		}
	}

	ImGui::EndCombo();
	return bChanged;
}

void DrawConsoleVariableCheckbox(const char* label, const char* name, ConsoleVariableControlRequest& edits)
{
	bool bValue = ReadConsoleVariableBool(name);
	const bool bValueChanged = ImGui::Checkbox(label, &bValue);
	if (bValueChanged)
	{
		edits.Entries.push_back({name, bValue ? "true" : "false"});
	}
}

int DrawConsoleVariableCombo(const char* label, const char* name, std::span<const ComboOption> options, ConsoleVariableControlRequest& edits)
{
	int value = ReadConsoleVariableInt(name);
	const bool bSelectOption = SelectOption(label, value, options);
	if (bSelectOption)
	{
		edits.Entries.push_back({name, std::to_string(value)});
	}

	return value;
}

void DrawConsoleVariableFloat(const char* label, const char* name, float step, const char* format, ConsoleVariableControlRequest& edits)
{
	float value = ReadConsoleVariableFloat(name);
	const bool bInputFloat = ImGui::InputFloat(label, &value, step, step * 10.0f, format);
	if (bInputFloat)
	{
		edits.Entries.push_back({name, ConsoleVariable<float>::FormatValue(value)});
	}
}
