#pragma once

#include <cstdint>

struct EditorWorkspaceLayout final
{
	enum class ScenePanelSide : std::uint8_t
	{
		Left,
		Right
	};

	static constexpr float SceneOutlinerWidth = 320.0f;
	static constexpr float SceneInspectorWidth = 560.0f;
	static constexpr float MinimumViewportExtent = 64.0f;

	static void BeginScenePanel(const char* title, ScenePanelSide side, float topInsetPixels, float& widthPixels) noexcept;
};
