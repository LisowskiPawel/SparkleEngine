#include "ImGui/ImGuiRenderPacketBuilder.h"

#include <imgui.h>

static bool AppendTextureUpload(UiRenderPacket& packet, ImTextureData& texture, UiTextureHandle handle)
{
	const bool bHasExtent = texture.Width > 0 && texture.Height > 0;
	const bool bRgbaPixels = texture.Pixels != nullptr && texture.Format == ImTextureFormat_RGBA32;
	if (!bHasExtent || !bRgbaPixels)
	{
		return false;
	}

	const std::size_t byteCount = static_cast<std::size_t>(texture.Width) * texture.Height * 4;
	const std::size_t offset = packet.TexturePixels.size();
	const auto* pixels = reinterpret_cast<const std::byte*>(texture.Pixels);
	packet.TexturePixels.insert(packet.TexturePixels.end(), pixels, pixels + byteCount);
	packet.TextureUploads.push_back(
		{
			.Texture = handle,
			.Width = static_cast<std::uint32_t>(texture.Width),
			.Height = static_cast<std::uint32_t>(texture.Height),
			.PixelOffset = static_cast<std::uint32_t>(offset),
			.PixelCount = static_cast<std::uint32_t>(byteCount)
		});
	return true;
}

static void AppendTextureUpdates(UiRenderPacket& packet, const ImDrawData& drawData)
{
	if (drawData.Textures == nullptr)
	{
		return;
	}

	for (ImTextureData* texture : *drawData.Textures)
	{
		if (texture == nullptr || texture->UniqueID <= 0)
		{
			continue;
		}

		const UiTextureHandle handle = UiTextureHandle::ImGuiTexture(static_cast<std::uint32_t>(texture->UniqueID));
		switch (texture->Status)
		{
			case ImTextureStatus_WantCreate:
			case ImTextureStatus_WantUpdates:
				if (AppendTextureUpload(packet, *texture, handle))
				{
					texture->SetTexID(static_cast<ImTextureID>(handle.Pack()));
					texture->SetStatus(ImTextureStatus_OK);
				}
				break;
			case ImTextureStatus_WantDestroy:
				packet.TextureReleases.push_back(handle);
				texture->SetTexID(ImTextureID_Invalid);
				texture->SetStatus(ImTextureStatus_Destroyed);
				break;
			default:
				break;
		}
	}
}

static void AppendDrawList(UiRenderPacket& packet, const ImDrawList& drawList)
{
	UiDrawList packetList{
		.VertexOffset = static_cast<std::uint32_t>(packet.Vertices.size()),
		.VertexCount = static_cast<std::uint32_t>(drawList.VtxBuffer.size()),
		.IndexOffset = static_cast<std::uint32_t>(packet.Indices.size()),
		.IndexCount = static_cast<std::uint32_t>(drawList.IdxBuffer.size()),
		.CommandOffset = static_cast<std::uint32_t>(packet.Commands.size()),
		.CommandCount = static_cast<std::uint32_t>(drawList.CmdBuffer.size())
	};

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
				.IndexOffset = command.IdxOffset,
				.VertexOffset = static_cast<std::int32_t>(command.VtxOffset),
				.Kind = command.UserCallback == ImDrawCallback_ResetRenderState ? UiDrawCommandKind::ResetRenderState : UiDrawCommandKind::Draw
			});
	}
	packet.DrawLists.push_back(packetList);
}

UiRenderPacket BuildViewportUiPacket(const ImDrawData& drawData, std::uint64_t viewportGeneration)
{
	UiRenderPacket packet{
		.UiFrameId = static_cast<std::uint64_t>(ImGui::GetFrameCount()),
		.ViewportGeneration = viewportGeneration,
		.PresentationMode = UiPresentationMode::Viewport,
		.DisplayPosition = {drawData.DisplayPos.x, drawData.DisplayPos.y},
		.DisplaySize = {drawData.DisplaySize.x, drawData.DisplaySize.y},
		.FramebufferScale = {drawData.FramebufferScale.x, drawData.FramebufferScale.y}
	};
	AppendTextureUpdates(packet, drawData);
	packet.Vertices.reserve(drawData.TotalVtxCount);
	packet.Indices.reserve(drawData.TotalIdxCount);
	packet.DrawLists.reserve(drawData.CmdListsCount);
	std::size_t commandCount = 0;
	for (const ImDrawList* drawList : drawData.CmdLists)
	{
		commandCount += drawList->CmdBuffer.size();
	}
	packet.Commands.reserve(commandCount);

	for (const ImDrawList* drawList : drawData.CmdLists)
	{
		AppendDrawList(packet, *drawList);
	}
	return packet;
}
