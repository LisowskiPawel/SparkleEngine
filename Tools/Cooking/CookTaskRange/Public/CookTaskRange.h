#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string_view>

namespace Cooking
{
	std::uint32_t CookWorkerCount() noexcept;

	void RunCookRange(
	    std::string_view label,
	    std::size_t count,
	    std::uint32_t workers,
	    const std::function<void(std::size_t)>& prepare,
	    const std::function<const std::filesystem::path&(std::size_t)>& source);
}
