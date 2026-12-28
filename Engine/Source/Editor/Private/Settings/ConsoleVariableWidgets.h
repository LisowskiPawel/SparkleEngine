// Editor controls bound to console variables: each shows a variable's current value and records the user's change to it.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"

#include <span>

struct ComboOption final
{
	const char* Label = "";
	int Value = 0;
};

// Returns true when the user picked another option.
bool SelectOption(const char* label, int& value, std::span<const ComboOption> options);

bool ReadConsoleVariableBool(const char* name);
int ReadConsoleVariableInt(const char* name);
float ReadConsoleVariableFloat(const char* name);

void DrawConsoleVariableCheckbox(const char* label, const char* name, ConsoleVariableControlRequest& edits);

// Returns the selection, including any edit made during this frame.
int DrawConsoleVariableCombo(const char* label, const char* name, std::span<const ComboOption> options, ConsoleVariableControlRequest& edits);
void DrawConsoleVariableFloat(const char* label, const char* name, float step, const char* format, ConsoleVariableControlRequest& edits);
