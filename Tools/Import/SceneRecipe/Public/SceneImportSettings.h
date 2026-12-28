// Source conventions and clip requirements declared in a scene recipe.

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

struct RequiredSourceAnimation final
{
	std::uint32_t sourceIndex;
	std::string name;
	std::size_t channelCount;
};

struct SceneImportSettings final
{
	std::optional<RequiredSourceAnimation> RequiredAnimation;
	bool bSpecularTextureIsOrm = false;
	bool bNormalMapYDown = false;
};
