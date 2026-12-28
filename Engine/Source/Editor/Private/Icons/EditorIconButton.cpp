// Shows a full-colour icon, such as an external tool's logo, as an editor button.

#include "Icons/EditorIconButton.h"

#include <cstring>

EditorIconButton::~EditorIconButton() noexcept
{
	if (m_atlas)
	{
		m_atlas->RemoveCustomRect(m_rectangle);
	}
}

bool EditorIconButton::Draw(const char* label, std::span<const std::uint8_t, 4096> pixels)
{
	constexpr int extent = 32;
	constexpr int rowBytes = extent * 4;
	m_atlas = ImGui::GetIO().Fonts;
	ImFontAtlasRect rect;
	const bool bRegistered = m_pixels == pixels.data() && m_atlas->GetCustomRect(m_rectangle, &rect);
	if (!bRegistered)
	{
		m_atlas->RemoveCustomRect(m_rectangle);
		m_pixels = pixels.data();
		m_rectangle = m_atlas->AddCustomRect(extent, extent, &rect);
		if (m_rectangle == ImFontAtlasRectId_Invalid)
		{
			return ImGui::Button(label);
		}
		IM_ASSERT(m_atlas->TexData->Format == ImTextureFormat_RGBA32);
		m_atlas->TexPixelsUseColors = true;
		for (int row = 0; row < extent; ++row)
		{
			const auto pixelsAt = m_atlas->TexData->GetPixelsAt(rect.x, rect.y + row);
			std::memcpy(pixelsAt, pixels.data() + row * rowBytes, rowBytes);
		}
	}

	const float size = ImGui::GetFontSize();
	return ImGui::ImageButton(label, m_atlas->TexRef, ImVec2(size, size), rect.uv0, rect.uv1);
}
