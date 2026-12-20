#pragma once

#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "Viewport/EditorViewportSettings.h"
#include "World/WorldReadView.h"

#include <cstdint>
#include <optional>

class EditorViewportSession final
{
public:
	void SynchronizeWorld(const WorldReadView& world) noexcept;
	RenderViewCameraData UpdateCamera(const CameraInputIntent& intent, float deltaSeconds) noexcept;

	EditorViewportSettings& GetSettings() noexcept { return m_settings; }

private:
	EditorViewportSettings m_settings;
	CameraNavigationState m_navigationState;
	RenderViewCameraData m_camera;
	std::optional<std::uint64_t> m_worldGeneration;
};
