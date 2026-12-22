#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <functional>
#include <string_view>

namespace Cooking
{
	void RunCookRange(
	    std::string_view label,
	    std::size_t count,
	    const std::function<void(std::size_t)>& prepare,
	    const std::function<const std::filesystem::path&(std::size_t)>& source,
	    std::optional<std::uint32_t> maximumWorkers = std::nullopt);
}
