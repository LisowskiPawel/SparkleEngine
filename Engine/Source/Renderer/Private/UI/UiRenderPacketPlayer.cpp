// Turns UI drawing recorded on another thread back into something the UI backend can render.

#include "UI/UiRenderPacketPlayer.h"

#include "RHI/Public/UI/ImGuiRendererBackend.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <limits>

UiRenderPacketPlayer::UiRenderPacketPlayer()
{
	m_drawData.CmdLists.push_back(&m_drawList);
	m_drawData.CmdListsCount = 1;
	m_drawData.Valid = true;
}

static void RequestRelease(ImTextureData& texture) noexcept
{
	texture.WantDestroyNextFrame = true;
	texture.SetStatus(ImTextureStatus_WantDestroy);
}

void UiRenderPacketPlayer::ReceiveTextures(const UiRenderPacket& packet)
{
	for (const UiTextureUpload& upload : packet.TextureUploads)
	{
		ApplyTextureUpload(packet, upload);
	}
	for (const UiTextureHandle handle : packet.TextureReleases)
	{
		if (ImTextureData* const texture = FindTexture(handle))
		{
			RequestRelease(*texture);
		}
	}
}

void UiRenderPacketPlayer::UpdateTextures(ImGuiRendererBackend& renderer)
{
	for (const std::unique_ptr<ImTextureData>& texture : m_textures)
	{
		if (texture->WantDestroyNextFrame)
		{
			// The backend destroys a texture once the frames that may still draw it have passed.
			++texture->UnusedFrames;
		}
		if (texture->Status != ImTextureStatus_OK)
		{
			renderer.UpdateTexture(*texture);
		}
	}
	std::erase_if(m_textures, [](const std::unique_ptr<ImTextureData>& texture) { return texture->WantDestroyNextFrame && texture->BackendUserData == nullptr; });
}

void UiRenderPacketPlayer::ApplyTextureUpload(const UiRenderPacket& packet, const UiTextureUpload& upload)
{
	const int width = static_cast<int>(upload.Width);
	const int height = static_cast<int>(upload.Height);
	ImTextureData* texture = FindTexture(upload.Texture);
	if (texture == nullptr)
	{
		texture = m_textures.emplace_back(std::make_unique<ImTextureData>()).get();
		texture->UniqueID = static_cast<int>(upload.Texture.Value);
		texture->Create(ImTextureFormat_RGBA32, width, height);
	}
	else if (texture->Status != ImTextureStatus_WantCreate)
	{
		texture->UpdateRect = ImTextureRect{.x = 0, .y = 0, .w = static_cast<unsigned short>(width), .h = static_cast<unsigned short>(height)};
		texture->SetStatus(ImTextureStatus_WantUpdates);
	}
	assert(upload.PixelCount == static_cast<std::uint32_t>(texture->GetSizeInBytes()));
	std::memcpy(texture->Pixels, packet.TexturePixels.data() + upload.PixelOffset, upload.PixelCount);
}

ImTextureData* UiRenderPacketPlayer::FindTexture(UiTextureHandle handle) const noexcept
{
	const auto texture = std::ranges::find_if(m_textures, [handle](const std::unique_ptr<ImTextureData>& candidate) { return static_cast<std::uint64_t>(candidate->UniqueID) == handle.Value; });
	return texture != m_textures.end() ? texture->get() : nullptr;
}

void UiRenderPacketPlayer::Render(const UiRenderPacket& packet, std::uint64_t viewportTextureId, ImGuiRendererBackend& renderer, RhiCommandList& commandList)
{
	PrepareGeometry(packet);
	PrepareCommands(packet, viewportTextureId);
	m_drawData.DisplayPos = {packet.DisplayPosition[0], packet.DisplayPosition[1]};
	m_drawData.DisplaySize = {packet.DisplaySize[0], packet.DisplaySize[1]};
	m_drawData.FramebufferScale = {packet.FramebufferScale[0], packet.FramebufferScale[1]};
	renderer.RenderDrawData(commandList, &m_drawData);
}

void UiRenderPacketPlayer::PrepareGeometry(const UiRenderPacket& packet)
{
	m_drawList.VtxBuffer.resize(static_cast<int>(packet.Vertices.size()));
	m_drawList.IdxBuffer.resize(static_cast<int>(packet.Indices.size()));
	std::ranges::transform(
		packet.Vertices,
		m_drawList.VtxBuffer.begin(),
		[](const UiDrawVertex& vertex) { return ImDrawVert{.pos = {vertex.Position[0], vertex.Position[1]}, .uv = {vertex.Uv[0], vertex.Uv[1]}, .col = vertex.Color}; });
	std::ranges::transform(packet.Indices, m_drawList.IdxBuffer.begin(), [](std::uint32_t index) { return static_cast<ImDrawIdx>(index); });
	m_drawData.TotalVtxCount = m_drawList.VtxBuffer.Size;
	m_drawData.TotalIdxCount = m_drawList.IdxBuffer.Size;
}

void UiRenderPacketPlayer::PrepareCommands(const UiRenderPacket& packet, std::uint64_t viewportTextureId)
{
	m_drawList.CmdBuffer.resize(0);
	for (const UiDrawCommand& source : packet.Commands)
	{
		ImTextureData* const texture = FindTexture(source.TextureHandle);
		const std::uint64_t textureId = source.TextureHandle == kViewportUiTexture ? viewportTextureId : 0u;
		if (texture == nullptr && textureId == 0u && source.Kind == UiDrawCommandKind::Draw)
		{
			continue;
		}

		ImDrawCmd command;
		command.ClipRect = {source.ClipRect[0], source.ClipRect[1], source.ClipRect[2], source.ClipRect[3]};
		command.TexRef = texture != nullptr ? texture->GetTexRef() : ImTextureRef(static_cast<ImTextureID>(textureId));
		command.ElemCount = source.ElementCount;
		command.IdxOffset = source.IndexOffset;
		command.VtxOffset = static_cast<unsigned int>(source.VertexOffset);
		command.UserCallback = source.Kind == UiDrawCommandKind::ResetRenderState ? ImDrawCallback_ResetRenderState : nullptr;
		m_drawList.CmdBuffer.push_back(command);
	}
}

void UiRenderPacketPlayer::ReleaseTextures(ImGuiRendererBackend& renderer) noexcept
{
	for (const std::unique_ptr<ImTextureData>& texture : m_textures)
	{
		texture->UnusedFrames = (std::numeric_limits<int>::max)();
		RequestRelease(*texture);
		renderer.UpdateTexture(*texture);
	}
	m_textures.clear();
}
