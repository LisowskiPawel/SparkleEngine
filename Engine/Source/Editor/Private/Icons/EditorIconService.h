// Shows a full-colour icon, such as an external tool's logo, as an editor button.

#pragma once

#include <imgui.h>
#include <cstdint>
#include <span>

class EditorIconService final
{
public:
	~EditorIconService() noexcept;
	bool DrawButton(const char* label, std::span<const std::uint8_t, 4096> pixels);

private:
	ImFontAtlas* m_atlas = nullptr;
	ImFontAtlasRectId m_rectangle = ImFontAtlasRectId_Invalid;
	const std::uint8_t* m_pixels = nullptr;
};
