#include "PCH.h"

#include "Viewport/EditorViewportSettings.h"
#include "Viewport/EditorViewportSettingsSerialization.h"

#include "Core/Public/Paths/ProductUserStatePaths.h"

#include <fstream>
#include <system_error>
#include <utility>

EditorViewportSettings::EditorViewportSettings() :
    EditorViewportSettings(Filesystem::GetProductUserStatePaths().SettingsRoot / "EditorViewport.ini")
{
}

EditorViewportSettings::EditorViewportSettings(std::filesystem::path path) :
    m_path(std::move(path))
{
	std::ifstream input(m_path);
	if (input)
	{
		EditorViewportSettingsSerialization::Read(input, m_state);
	}
}

void EditorViewportSettings::Apply(EditorViewportSettingsState state) noexcept
{
	if (m_state == state)
	{
		return;
	}

	m_state = state;
	std::error_code errorCode;
	std::filesystem::create_directories(m_path.parent_path(), errorCode);
	if (!errorCode)
	{
		std::ofstream output(m_path, std::ios::trunc);
		if (output)
		{
			EditorViewportSettingsSerialization::Write(output, m_state);
		}
	}
}
