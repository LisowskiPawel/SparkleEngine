// Hands a finished editor UI frame to the renderer in the form the renderer draws.

#include "ImGui/ImGuiRenderPacketBuilder.h"

#include <imgui.h>

#include <span>

static void AppendTextureUpload(UiRenderPacket& packet, const ImTextureData& texture, UiTextureHandle handle)
{
	IM_ASSERT(texture.Format == ImTextureFormat_RGBA32);
	const std::span<const std::byte> pixels = std::as_bytes(std::span(texture.Pixels, static_cast<std::size_t>(texture.GetSizeInBytes())));
	packet.TextureUploads.push_back(
		{
			.Texture = handle,
			.Width = static_cast<std::uint32_t>(texture.Width),
			.Height = static_cast<std::uint32_t>(texture.Height),
			.PixelOffset = static_cast<std::uint32_t>(packet.TexturePixels.size()),
			.PixelCount = static_cast<std::uint32_t>(pixels.size())
		});
	packet.TexturePixels.insert(packet.TexturePixels.end(), pixels.begin(), pixels.end());
}

static void AppendTextureUpdates(UiRenderPacket& packet, const ImVector<ImTextureData*>& textures)
{
	for (ImTextureData* texture : textures)
	{
		const UiTextureHandle handle = UiTextureHandle::ImGuiTexture(static_cast<std::uint32_t>(texture->UniqueID));
		if (texture->Status == ImTextureStatus_WantDestroy)
		{
			packet.TextureReleases.push_back(handle);
			texture->SetTexID(ImTextureID_Invalid);
			texture->SetStatus(ImTextureStatus_Destroyed);
		}
		else if (texture->Status == ImTextureStatus_WantCreate || texture->Status == ImTextureStatus_WantUpdates)
		{
			AppendTextureUpload(packet, *texture, handle);
			texture->SetTexID(static_cast<ImTextureID>(handle.Pack()));
			texture->SetStatus(ImTextureStatus_OK);
		}
	}
}

static void AppendDrawList(UiRenderPacket& packet, const ImDrawList& drawList)
{
	const auto vertexBase = static_cast<std::int32_t>(packet.Vertices.size());
	const auto indexBase = static_cast<std::uint32_t>(packet.Indices.size());

	for (const ImDrawVert& vertex : drawList.VtxBuffer)
	{
		packet.Vertices.push_back(UiDrawVertex{.Position = {vertex.pos.x, vertex.pos.y}, .Uv = {vertex.uv.x, vertex.uv.y}, .Color = vertex.col});
	}
	packet.Indices.insert(packet.Indices.end(), drawList.IdxBuffer.begin(), drawList.IdxBuffer.end());
	for (const ImDrawCmd& command : drawList.CmdBuffer)
	{
		packet.Commands.push_back(
			UiDrawCommand{
				.ClipRect = {command.ClipRect.x, command.ClipRect.y, command.ClipRect.z, command.ClipRect.w},
				.TextureHandle = UiTextureHandle::Unpack(static_cast<std::uint64_t>(command.GetTexID())),
				.ElementCount = command.ElemCount,
				.IndexOffset = indexBase + command.IdxOffset,
				.VertexOffset = vertexBase + static_cast<std::int32_t>(command.VtxOffset),
				.Kind = command.UserCallback == ImDrawCallback_ResetRenderState ? UiDrawCommandKind::ResetRenderState : UiDrawCommandKind::Draw
			});
	}
}

UiRenderPacket BuildViewportUiPacket(const ImDrawData& drawData, std::uint64_t viewportGeneration)
{
	UiRenderPacket packet{
		.UiFrameId = static_cast<std::uint64_t>(ImGui::GetFrameCount()),
		.ViewportGeneration = viewportGeneration,
		.DisplayPosition = {drawData.DisplayPos.x, drawData.DisplayPos.y},
		.DisplaySize = {drawData.DisplaySize.x, drawData.DisplaySize.y},
		.FramebufferScale = {drawData.FramebufferScale.x, drawData.FramebufferScale.y}
	};
	AppendTextureUpdates(packet, *drawData.Textures);
	packet.Vertices.reserve(drawData.TotalVtxCount);
	packet.Indices.reserve(drawData.TotalIdxCount);
	for (const ImDrawList* drawList : drawData.CmdLists)
	{
		AppendDrawList(packet, *drawList);
	}
	return packet;
}
