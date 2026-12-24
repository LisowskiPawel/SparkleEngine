#include "RenderingSettings/EngineRenderingSettingsPersistence.h"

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

	static std::string ReadConfig(const std::filesystem::path& path)
	{
		std::string text;
		std::string failure;
		if (!Files::TryReadAllText(path, text, failure))
		{
			throw Diagnostics::Error(failure);
		}
		return text;
	}
}

void EngineRenderingSettingsPersistence::Apply()
{
	const auto path = GetUserConfigPath();
	if (std::filesystem::exists(path))
	{
		const auto document = ReadConfig(path);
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
	const auto document = std::filesystem::exists(path) ? ReadConfig(path) : std::string{};
	const auto output = EngineRenderingConfig::ReplaceSection(document, state);
	std::string failure;
	if (!Files::TryWriteAllTextAtomic(path, output, failure))
	{
		throw Diagnostics::Error(failure);
	}
}
