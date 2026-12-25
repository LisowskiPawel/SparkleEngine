// Declares 64-bit FNV-1a hashing over bytes, text and trivially copyable values.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <string_view>
#include <type_traits>

namespace Hash
{
	inline constexpr uint64_t kFnv64OffsetBasis = 14695981039346656037ull;
	inline constexpr uint64_t kFnv64Prime = 1099511628211ull;

	SPARKLE_CORE_API uint64_t FinalizeFnv1a64(uint64_t hash) noexcept;
	SPARKLE_CORE_API uint64_t ContinueFnv1a64(uint64_t hash, const void* data, size_t size) noexcept;

	template <typename TValue> uint64_t ContinueFnv1a64Value(uint64_t hash, const TValue& value) noexcept
	{
		static_assert(std::is_trivially_copyable_v<TValue>, "FNV value hashing requires trivially-copyable values");
		return ContinueFnv1a64(hash, &value, sizeof(TValue));
	}

	SPARKLE_CORE_API uint64_t Fnv1a64(std::string_view str) noexcept;
	SPARKLE_CORE_API uint64_t Fnv1a64(const void* data, size_t size) noexcept;
}
