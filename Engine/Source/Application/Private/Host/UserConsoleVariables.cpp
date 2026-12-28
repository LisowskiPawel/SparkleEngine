// Loads and saves the user's console variable settings for the product.

#include "Host/UserConsoleVariables.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Console/ConsoleVariableConfig.h"

#include <exception>
#include <filesystem>

static std::filesystem::path GetConfigPath()
{
	return Filesystem::GetUserStateRootPath() / "Settings" / "ConsoleVariables.ini";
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
		return error.what();
	}
}
