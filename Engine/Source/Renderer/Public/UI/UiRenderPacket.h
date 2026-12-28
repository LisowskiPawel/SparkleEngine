// The UI's drawing for one frame, in a form that can cross from the thread that builds it to the thread that renders it.

#pragma once

#include "Renderer/Public/UI/UiTextureHandle.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct UiDrawVertex final
{
	std::array<float, 2> Position = {};
	std::array<float, 2> Uv = {};
	std::uint32_t Color = 0;
};

enum class UiDrawCommandKind : std::uint8_t
{
	Draw,
	ResetRenderState
};

struct UiDrawCommand final
{
	std::array<float, 4> ClipRect = {};
	UiTextureHandle TextureHandle = {};
	std::uint32_t ElementCount = 0;
	std::uint32_t IndexOffset = 0;
	std::int32_t VertexOffset = 0;
	UiDrawCommandKind Kind = UiDrawCommandKind::Draw;
};

struct UiTextureUpload final
{
	UiTextureHandle Texture;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t PixelOffset = 0;
	std::uint32_t PixelCount = 0;
};

// Texture changes must reach the renderer even if the frame cannot be drawn.
struct UiTextureUpdates final
{
	std::vector<std::byte> Pixels;
	std::vector<UiTextureUpload> Uploads;
	std::vector<UiTextureHandle> Releases;
};

struct UiDrawData final
{
	std::array<float, 2> DisplayPosition = {};
	std::array<float, 2> DisplaySize = {};
	std::array<float, 2> FramebufferScale = {1.0f, 1.0f};
	std::vector<UiDrawVertex> Vertices;
	std::vector<std::uint32_t> Indices;
	std::vector<UiDrawCommand> Commands;

	bool HasDrawData() const noexcept
	{
		const bool bHasArea = DisplaySize[0] > 0.0f && DisplaySize[1] > 0.0f;
		const bool bDrawData = bHasArea && !Commands.empty();
		return bDrawData;
	}
};

// Both move together across the thread boundary so draws see the matching texture changes.
struct UiRenderPacket final
{
	UiTextureUpdates Textures;
	UiDrawData Draw;
};
