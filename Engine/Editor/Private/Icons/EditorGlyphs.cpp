#include "Icons/EditorGlyphs.h"

#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <filesystem>
#include <imgui.h>

namespace EditorGlyphs
{
	void MergeIntoDefaultFont(float bodySizePixels)
	{
		ImGuiIO& io = ImGui::GetIO();
		std::error_code fileError;
		const auto iconFont = Filesystem::GetExecutableDirectory() / "Fonts" / "SparkleEditorIcons.ttf";
		if (std::filesystem::is_regular_file(iconFont, fileError))
		{
			ImFontConfig config;
			config.MergeMode = true;
			config.PixelSnapH = true;
			config.GlyphMinAdvanceX = bodySizePixels;
			const std::string path = Strings::ToNarrow(iconFont.wstring());
			io.Fonts->AddFontFromFileTTF(path.c_str(), bodySizePixels * 0.86f, &config);
		}
	}

	std::string Label(std::string_view glyph, std::string_view text)
	{
		std::string label;
		label.reserve(glyph.size() + 1 + text.size());
		label.append(glyph);
		label += ' ';
		label.append(text);
		return label;
	}
}
