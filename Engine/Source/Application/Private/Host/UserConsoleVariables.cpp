// Loads and saves the user's console variable settings for the product.

#include "Host/UserConsoleVariables.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Console/ConsoleVariableConfig.h"

#include <exception>
#include <filesystem>

static std::filesystem::path GetConfigPath()
{
	const auto configPath = Filesystem::GetUserStateRootPath() / "Settings" / "ConsoleVariables.ini";
	return configPath;
}

void LoadUserConsoleVariables()
{
	const std::filesystem::path path = GetConfigPath();
	LoadConsoleVariableConfig(path);
}

std::string SaveUserConsoleVariables(std::span<const ConsoleVariableControlValue> edited)
{
	try
	{
		const std::filesystem::path path = GetConfigPath();
		SaveConsoleVariableConfig(path, edited);
		return {};
	}
	catch (const std::exception& error)
	{
		auto saveUserConsoleVariables = error.what();
		return saveUserConsoleVariables;
	}
}
