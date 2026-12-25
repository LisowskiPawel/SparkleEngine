// Limits the memory one scene load may allocate for its decoded assets.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace Assets
{
	// A load reserves its decoded allocations before it makes them. Reservations last for the whole load.
	class SPARKLE_ASSETS_API AssetLoadBudget final
	{
	public:
		explicit AssetLoadBudget(std::uint64_t maximumBytes = 2ull * 1024ull * 1024ull * 1024ull) noexcept;

		void Reserve(std::size_t count, std::size_t elementSize = 1);

	private:
		const std::uint64_t m_maximumBytes;
		std::atomic<std::uint64_t> m_reservedBytes{0};
	};
}
