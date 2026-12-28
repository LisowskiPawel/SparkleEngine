// Draws the frame's UI over the presented image and makes the viewport's image available to it.

#pragma once

#include "RHI/Public/Resources/RhiResourceState.h"

#include <memory>

class ImGuiRendererBackend;
class PooledResource;
class RhiDeviceResources;
class UiRenderPacketPlayer;
struct UiDrawData;
struct UiTextureUpdates;

class UiFrameRenderer final
{
public:
	// A frontend without UI leaves the backend uninitialized and sends no packets to draw.
	UiFrameRenderer(RhiDeviceResources& deviceResources, bool bUiEnabled);
	~UiFrameRenderer() noexcept;

	UiFrameRenderer(const UiFrameRenderer&) = delete;
	UiFrameRenderer& operator=(const UiFrameRenderer&) = delete;

	// Takes over the packet's texture changes, whether or not a frame is drawn for it.
	void ReceiveTextures(const UiTextureUpdates& updates);
	void BeginFrame() noexcept;

	// The viewport's texture is null until a frame has rendered it.
	void Render(const UiDrawData& draw, PooledResource* viewportTexture) noexcept;

private:
	void TransitionViewport(PooledResource& texture, RhiResourceState after) noexcept;

	RhiDeviceResources& m_deviceResources;
	ImGuiRendererBackend& m_backend;
	// Exists only when the UI is enabled.
	std::unique_ptr<UiRenderPacketPlayer> m_packetPlayer;
};
