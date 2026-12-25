// Turns UI drawing recorded on another thread back into something the UI backend can render.

#pragma once

#include "Renderer/Public/UI/UiTextureHandle.h"

#include "Renderer/Public/UI/UiRenderPacket.h"

#include <memory>

class RhiCommandList;
class RhiImGuiRenderer;
struct ImTextureData;

class UiRenderPacketPlayer final
{
public:
	UiRenderPacketPlayer();
	~UiRenderPacketPlayer() noexcept;

	UiRenderPacketPlayer(const UiRenderPacketPlayer&) = delete;
	UiRenderPacketPlayer& operator=(const UiRenderPacketPlayer&) = delete;

	void SynchronizeTextures(const UiRenderPacket& packet, RhiImGuiRenderer& renderer);
	void Render(const UiRenderPacket& packet, UiTextureHandle viewportTexture, std::uint64_t viewportTextureId, RhiImGuiRenderer& renderer, RhiCommandList& commandList);
	void Shutdown(RhiImGuiRenderer& renderer) noexcept;

private:
	struct PlaybackStorage;

	void ApplyTextureChanges(const UiRenderPacket& packet);
	void ApplyTextureUpload(const UiRenderPacket& packet, const UiTextureUpload& upload);
	void QueueTextureRelease(UiTextureHandle handle) noexcept;
	ImTextureData* FindTexture(UiTextureHandle handle) const noexcept;
	void RetireReleasedTextures() noexcept;
	void PrepareGeometry(const UiRenderPacket& packet, UiTextureHandle viewportTexture, std::uint64_t viewportTextureId);
	void PrepareDrawData(const UiRenderPacket& packet);

	std::unique_ptr<PlaybackStorage> m_storage;
};
