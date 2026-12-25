// Draws the frame's UI over the presented image and makes the viewport's image available to it.

#pragma once

#include "Renderer/Public/UI/UiTextureHandle.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <cstdint>
#include <memory>

class FrameGraph;
class RhiDeviceResources;
class UiRenderPacketPlayer;
struct UiRenderPacket;
struct FrameGraphTextureHandle;
struct ViewportFrameProducts;

class UiFrameRenderer final
{
public:
	UiFrameRenderer(RhiDeviceResources& deviceResources, bool bOwnsBackend);
	~UiFrameRenderer() noexcept;

	UiFrameRenderer(const UiFrameRenderer&) = delete;
	UiFrameRenderer& operator=(const UiFrameRenderer&) = delete;

	UiTextureHandle GetViewportTexture() const noexcept { return m_viewportTexture; }

	void BeginFrame() noexcept;
	void Render(const UiRenderPacket& packet, FrameGraph* frameGraph, const ViewportFrameProducts& viewportProducts) noexcept;

private:
	bool BeginViewportPresentation(FrameGraph& frameGraph, const ViewportFrameProducts& viewportProducts) noexcept;
	void RenderViewport(const UiRenderPacket& packet, FrameGraph* frameGraph, const ViewportFrameProducts& viewportProducts) noexcept;
	void TransitionViewportProduct(FrameGraph& frameGraph, FrameGraphTextureHandle texture, RhiResourceState resourceState) noexcept;

	RhiDeviceResources& m_deviceResources;
	std::unique_ptr<UiRenderPacketPlayer> m_packetPlayer;
	UiTextureHandle m_viewportTexture;
	std::uint64_t m_viewportTextureId = 0;
	bool m_bOwnsBackend = false;
};
