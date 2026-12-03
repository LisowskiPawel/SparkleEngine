#include "PCH.h"

#include "Level/Parsing/SkySectionParser.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <ostream>
#include <iomanip>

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
		if (!IsRelativeSkyTexture(reference))
		{
			return false;
		}
		const auto resolved = Filesystem::ResolveCookedTexturePath(reference);
		return resolved && Paths::IsUnderRoot(*resolved, Filesystem::GetCookedTextureRootPath());
	}

	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky)
	{
		if (sky && !CanUseSkyTexture(sky->skyTexture.texturePath))
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->skyTexture.texturePath);
		}
	}

	void ParseSkySectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc)
	{
		if (!levelDesc.sky)
		{
			levelDesc.sky.emplace();
		}

		SceneSkyDesc& sky = *levelDesc.sky;
		if (key == "Enabled")
		{
			sky.bEnabled = ParseBool(value, "sky enabled value");
		}
		else if (key == "Color")
		{
			sky.color = ParseFloat3(value, "sky color");
		}
		else if (key == "Brightness")
		{
			sky.brightness = ParseFloat(value, "sky brightness");
		}
		else if (key == "Texture")
		{
			sky.skyTexture.texturePath = Strings::UnquoteCopy(value);
			const bool bHasTexture = !sky.skyTexture.texturePath.empty();
			if (bHasTexture && !IsRelativeSkyTexture(sky.skyTexture.texturePath))
			{
				throw Diagnostics::Error("Sky texture must be a relative cooked texture reference.");
			}
			sky.skyTexture.textureGroup = TextureGroup::HdrColor;
		}
		else
		{
			throw Diagnostics::Error("Unsupported sky field: " + std::string(key));
		}
	}

	void WriteSkySection(std::ostream& output, const LevelDesc& levelDesc)
	{
		if (!levelDesc.sky)
		{
			return;
		}

		const SceneSkyDesc& sky = *levelDesc.sky;
		output << std::setprecision(9);
		output << "[Sky]\n";
		output << "Enabled = " << (sky.bEnabled ? "true" : "false") << "\n";
		output << "Color = " << sky.color.x << ", " << sky.color.y << ", " << sky.color.z << "\n";
		output << "Brightness = " << sky.brightness << "\n";
		output << "Texture = " << sky.skyTexture.texturePath << "\n\n";
	}
}
