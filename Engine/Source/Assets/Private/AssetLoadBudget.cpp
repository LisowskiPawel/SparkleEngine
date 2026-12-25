// Limits the memory one scene load may allocate for its decoded assets.

#include "Assets/Public/AssetLoadBudget.h"

#include "Core/Public/Diagnostics/Error.h"

namespace Assets
{
	AssetLoadBudget::AssetLoadBudget(std::uint64_t maximumBytes) noexcept :
	    m_maximumBytes(maximumBytes)
	{
	}

	void AssetLoadBudget::Reserve(std::size_t count, std::size_t elementSize)
	{
		std::uint64_t used = m_reservedBytes.load(std::memory_order_relaxed);
		for (;;)
		{
			if (elementSize != 0 && count > (m_maximumBytes - used) / elementSize)
			{
				throw Diagnostics::Error("Scene load exceeds its decoded-allocation budget.");
			}

			const std::uint64_t next = used + count * elementSize;
			if (m_reservedBytes.compare_exchange_weak(used, next, std::memory_order_relaxed))
			{
				return;
			}
		}
	}
}
