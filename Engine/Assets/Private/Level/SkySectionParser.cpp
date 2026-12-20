#include "Level/LevelSections.h"
#include "Level/LevelTextFields.h"
#include "Assets/Public/Level/LevelDocument.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <ostream>

namespace LevelParsing
{
	static bool IsRelativeSkyTexture(const std::filesystem::path& path)
	{
		const bool bCookedReference = path.has_filename() && Paths::GetLowercaseExtension(path) == L".stex";
		const bool bRelative = !path.has_root_path() && std::ranges::none_of(path, [](const auto& part) { return part == L"." || part == L".."; });
		return bCookedReference && bRelative;
	}

	bool CanUseSkyTexture(std::string_view texture)
	{
		if (texture.empty())
		{
			return true;
		}
		const std::filesystem::path reference(texture);
		const auto resolved = IsRelativeSkyTexture(reference) ? Filesystem::ResolveCookedTexturePath(reference) : std::nullopt;
		return resolved && Paths::IsUnderRoot(*resolved, Filesystem::GetCookedTextureRootPath());
	}

	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky)
	{
		if (sky && !CanUseSkyTexture(sky->skyTexture.texturePath))
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->skyTexture.texturePath);
		}
	}

	template <typename Sky, typename Field> static void SkyFields(Sky& sky, Field&& field)
	{
		field("Enabled", sky.bEnabled);
		field("Color", sky.color);
		field("Brightness", sky.brightness);
		field("Texture", sky.skyTexture.texturePath);
	}

	void ParseSkySectionField(std::string_view key, std::string_view value, LevelDesc& description)
	{
		auto& sky = description.sky ? *description.sky : description.sky.emplace();
		LevelFieldReader read{key, value};
		SkyFields(sky, read);
		if (!read.bRead)
		{
			throw Diagnostics::Error("Unsupported sky field: " + std::string(key));
		}
		const auto& texture = sky.skyTexture.texturePath;
		const bool bHasTextureField = key == "Texture" && !texture.empty();
		if (bHasTextureField && !IsRelativeSkyTexture(texture))
		{
			throw Diagnostics::Error("Sky texture must be a relative cooked texture reference.");
		}
	}

	void WriteSkySection(std::ostream& output, const LevelDesc& description)
	{
		if (description.sky)
		{
			output << "[Sky]\n";
			SkyFields(*description.sky, LevelFieldWriter{output});
			output << '\n';
		}
	}
}
