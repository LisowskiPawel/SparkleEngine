#pragma once

#include <filesystem>
#include <functional>
#include <string_view>

namespace Cooking
{
	void RunCookRange(
		std::string_view label,
		std::size_t count,
		const std::function<void(std::size_t)>& prepare,
		const std::function<const std::filesystem::path&(std::size_t)>& source);
}
