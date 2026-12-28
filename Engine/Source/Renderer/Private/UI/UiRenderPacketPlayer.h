// Turns UI drawing recorded on another thread back into something the UI backend can render.

#pragma once

#include "Renderer/Public/UI/UiRenderPacket.h"

#include <imgui.h>

#include <memory>
#include <vector>

class RhiCommandList;
class ImGuiRendererBackend;

class UiRenderPacketPlayer final
{
public:
	UiRenderPacketPlayer();

	UiRenderPacketPlayer(const UiRenderPacketPlayer&) = delete;
	UiRenderPacketPlayer& operator=(const UiRenderPacketPlayer&) = delete;

	// Every packet has to pass through here, also one that is not drawn: ImGui reports a change to a texture only once.
	void ReceiveTextures(const UiRenderPacket& packet);
	void UpdateTextures(ImGuiRendererBackend& renderer);

	// A command that shows the viewport is left out while there is no texture id for it.
	void Render(const UiRenderPacket& packet, std::uint64_t viewportTextureId, ImGuiRendererBackend& renderer, RhiCommandList& commandList);
	void ReleaseTextures(ImGuiRendererBackend& renderer) noexcept;

private:
	void ApplyTextureUpload(const UiRenderPacket& packet, const UiTextureUpload& upload);
	ImTextureData* FindTexture(UiTextureHandle handle) const noexcept;
	void PrepareGeometry(const UiRenderPacket& packet);
	void PrepareCommands(const UiRenderPacket& packet, std::uint64_t viewportTextureId);

	ImDrawList m_drawList{nullptr};
	ImDrawData m_drawData;
	std::vector<std::unique_ptr<ImTextureData>> m_textures;
};
