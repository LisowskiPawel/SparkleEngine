// The editor workspace's side-panel widths and the placement of a side panel against its screen edge.

#pragma once

#include <cstdint>

enum class ScenePanelSide : std::uint8_t
{
	Left,
	Right
};

struct EditorWorkspaceLayout final
{
	static constexpr float MinimumViewportExtent = 64.0f;

	float OutlinerWidth = 320.0f;
	float InspectorWidth = 560.0f;

	static void BeginScenePanel(const char* title, ScenePanelSide side, float topInsetPixels, float& widthPixels) noexcept;
};
