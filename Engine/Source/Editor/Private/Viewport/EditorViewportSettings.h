// The user's saved preferences for the editor viewport's camera and exposure.

#pragma once

#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigationSettings.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <filesystem>

struct EditorViewportSettingsState final
{
	CameraNavigationSettings Navigation;
	CameraProjectionKind ProjectionKind = CameraProjectionKind::Perspective;
	float OrthographicHeightMeters = 10.0f;
	ViewportExposureOverrides Exposure;

	bool operator==(const EditorViewportSettingsState&) const noexcept = default;
};

class EditorViewportSettings final
{
public:
	EditorViewportSettings();

	const EditorViewportSettingsState& GetState() const noexcept { return m_state; }

	void Apply(EditorViewportSettingsState state) noexcept;

private:
	std::filesystem::path m_path;
	EditorViewportSettingsState m_state;
};
