#include "Icons/EditorIcon.h"

#include <iterator>

namespace EditorIcons
{
	// Font Awesome Free Solid 6.7.1, in EditorIcon order.
	constexpr const char* glyphs[] = {
	    "\xef\x81\xbc", // FolderOpen
	    "\xef\x80\xb0", // Camera
	    "\xef\x83\xa7", // Light
	    "\xef\x86\x85", // DirectionalLight
	    "\xef\x86\x92", // PointLight
	    "\xef\x85\x80", // SpotLight
	    "\xef\x83\x88", // RectLight
	    "\xef\x83\x82", // Sky
	    "\xef\x86\xb2", // StaticMesh
	    "\xef\x86\x83", // SkinnedMesh
	    "\xef\x81\xae", // EyeVisible
	    "\xef\x81\xb0", // EyeHidden
	    "\xef\x83\xa2", // Reset
	    "\xef\x80\x93", // Settings
	    "\xef\x83\x87", // Save
	    "\xef\x8b\x9b", // Shader
	    "\xef\x87\x80", // Reload
	    "\xef\x80\x82", // Search
	    "\xef\x89\xb9", // Level
	    "\xef\x97\xbd", // ViewMode
	    "\xef\x86\x85", // ViewLit
	    "\xef\x94\xbf", // ViewDiffuse
	    "\xef\x81\x87", // ViewNormal
	    "\xef\x9b\xbc", // ViewRoughness
	    "\xef\x81\xb6", // ViewMetallic
	    "\xef\x81\xad", // ViewEmissive
	    "\xef\x81\x82", // ViewAmbientOcclusion
	    "\xef\x81\x83", // ViewSubsurfaceColor
	    "\xef\x9d\xb3", // ViewSubsurfaceStrength
	    "\xef\x83\xa7", // ViewDirectDiffuse
	    "\xef\x8e\xa5", // ViewDirectSpecular
	    "\xef\x97\x92", // ViewDirectSubsurface
	    "\xef\x81\x99", // Help
	    "\xef\x87\xb8", // Clear
	    "\xef\x83\x85", // Copy
	    "\xef\x84\xa0", // Console
	};
	static_assert(std::size(glyphs) == static_cast<std::size_t>(EditorIcon::Count));

	const char* GetEditorIconGlyph(EditorIcon icon) noexcept
	{
		const auto index = static_cast<std::size_t>(icon);
		return index < std::size(glyphs) ? glyphs[index] : "";
	}

	std::string MakeIconLabel(EditorIcon icon, const char* label)
	{
		std::string result = GetEditorIconGlyph(icon);
		if (label != nullptr && label[0] != '\0')
		{
			result += ' ';
			result += label;
		}
		return result;
	}
}
