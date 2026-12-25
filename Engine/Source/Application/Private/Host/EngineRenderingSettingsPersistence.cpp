#include "Host/EngineRenderingSettingsPersistence.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <filesystem>
#include <string>

namespace EngineRenderingSettingsPersistence
{
	static std::filesystem::path GetUserConfigPath()
	{
		return Filesystem::GetProductUserStatePaths().SettingsRoot / "EngineRendering.ini";
	}
}

void EngineRenderingSettingsPersistence::Apply()
{
	const auto path = GetUserConfigPath();
	if (std::filesystem::exists(path))
	{
		const auto document = Files::ReadFileText(path);
		try
		{
			EngineRenderingConfig::Apply(document);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::string(error.what()) + " in " + path.string());
		}
	}
}

void EngineRenderingSettingsPersistence::Write(const EngineRenderingSettingsState& state)
{
	const auto path = GetUserConfigPath();
	const auto document = std::filesystem::exists(path) ? Files::ReadFileText(path) : std::string{};
	const auto updatedDocument = EngineRenderingConfig::ReplaceSection(document, state);
	Files::WriteFileTextAtomic(path, updatedDocument);
}
