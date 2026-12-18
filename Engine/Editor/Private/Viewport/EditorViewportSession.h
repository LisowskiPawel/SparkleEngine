#pragma once

#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "Viewport/EditorViewportSettings.h"
#include "World/WorldReadView.h"

#include <cstdint>
#include <span>

class EditorViewportSession final
{
public:
	EditorViewportSession();

	void SynchronizeWorld(std::span<const WorldCameraReadData> cameras, std::uint64_t worldGeneration) noexcept;
	RenderViewCameraData UpdateCamera(const CameraInputIntent& intent, float deltaSeconds, RenderViewportExtent extent) noexcept;

	EditorViewportSettings& GetSettings() noexcept { return m_settings; }

private:
	EditorViewportSettings m_settings;
	CameraNavigationState m_navigationState;
	RenderViewCameraData m_camera;
	std::uint64_t m_worldGeneration = 0;
	bool m_bCameraInitialized = false;
};
