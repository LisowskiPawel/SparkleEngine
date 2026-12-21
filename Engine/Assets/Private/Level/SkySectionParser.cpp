#include "Level/LevelSections.h"
#include "Level/LevelTextFields.h"
#include "Assets/Public/Level/LevelDocument.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <ostream>

namespace LevelParsing
{
	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky)
	{
		const bool bHasReference = sky && !sky->texturePath.empty();
		if (bHasReference && !Filesystem::ResolveCookedTexturePath(sky->texturePath))
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->texturePath);
		}
	}

	template <typename Sky, typename Field> static void SkyFields(Sky& sky, Field&& field)
	{
		field("Enabled", sky.bEnabled);
		field("Color", sky.color);
		field("Brightness", sky.brightness);
		field("Texture", sky.texturePath);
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
		const auto& texture = sky.texturePath;
		const bool bHasTextureField = key == "Texture" && !texture.empty();
		if (bHasTextureField && !Filesystem::IsCookedTextureReference(texture))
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
