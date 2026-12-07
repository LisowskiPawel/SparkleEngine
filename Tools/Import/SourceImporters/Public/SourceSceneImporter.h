#pragma once

#include "Types/ImportedScene.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string_view>

struct RequiredSourceAnimation final
{
	std::uint32_t sourceIndex;
	std::string_view name;
	std::size_t channelCount;
};

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, std::optional<RequiredSourceAnimation> requiredAnimation);
