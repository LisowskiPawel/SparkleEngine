#pragma once

#include <cstddef>
#include <cstdint>

namespace Cooking
{
	using CookRange = void (*)(std::uint32_t begin, std::uint32_t end, std::uint32_t thread, void* context) noexcept;

	std::uint32_t CookWorkerCount() noexcept;
	void RunCookRange(std::size_t count, std::uint32_t workers, CookRange run, void* context);
}
