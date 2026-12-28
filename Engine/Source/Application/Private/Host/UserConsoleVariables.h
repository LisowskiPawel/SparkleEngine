// Loads and saves the user's console variable settings for the product.

#pragma once

#include "Application/Public/ApplicationAPI.h"
#include "Core/Public/Console/ConsoleVariableControl.h"

#include <span>
#include <string>

void LoadUserConsoleVariables();

// Returns why the settings could not be saved, or an empty string.
SPARKLE_APPLICATION_API std::string SaveUserConsoleVariables(std::span<const ConsoleVariableControlValue> edited);
