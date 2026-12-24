#pragma once

#include <cstdint>

struct EditorWorkspaceLayout final
{
	enum class ScenePanelSide : std::uint8_t
	{
		Left,
		Right
	};

	float OutlinerWidth = 320.0f;
	float InspectorWidth = 560.0f;
	static constexpr float MinimumViewportExtent = 64.0f;

	static void BeginScenePanel(const char* title, ScenePanelSide side, float topInsetPixels, float& widthPixels) noexcept;
};
