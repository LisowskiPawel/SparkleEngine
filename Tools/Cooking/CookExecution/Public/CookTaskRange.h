// Runs one cook step over many items in parallel and attributes a failure to its source item.

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string_view>

// Every thread holds its item in memory while cooking it, so the thread count bounds the memory of a cook.
inline constexpr std::uint32_t DefaultCookThreadCount = 4;

void RunCookRange(
	std::string_view label,
	std::size_t count,
	const std::function<void(std::size_t)>& prepare,
	const std::function<std::filesystem::path(std::size_t)>& source,
	std::uint32_t maximumThreadCount = DefaultCookThreadCount);
