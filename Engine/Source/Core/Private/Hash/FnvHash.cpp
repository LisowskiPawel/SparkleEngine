// Fast non-cryptographic 64-bit hashing of bytes, text and plain values.

#include "PCH.h"
#include "Core/Public/Hash/FnvHash.h"

namespace Hash
{
	static constexpr uint64_t Fnv64Prime = 1099511628211ull;

	uint64_t FinalizeFnv1a64(uint64_t hash) noexcept
	{
		const auto finalizeFnv1a64 = hash != 0 ? hash : kFnv64OffsetBasis;
		return finalizeFnv1a64;
	}

	uint64_t ContinueFnv1a64(uint64_t hash, const void* data, size_t size) noexcept
	{
		const auto* bytes = static_cast<const unsigned char*>(data);
		for (size_t index = 0; index < size; ++index)
		{
			hash ^= static_cast<uint64_t>(bytes[index]);
			hash *= Fnv64Prime;
		}

		return hash;
	}

	uint64_t Fnv1a64(std::string_view str) noexcept
	{
		auto* const strData = str.data();
		const auto strLength = str.size();
		auto fnv1a64 = ContinueFnv1a64(kFnv64OffsetBasis, strData, strLength);
		return fnv1a64;
	}

	uint64_t Fnv1a64(const void* data, size_t size) noexcept
	{
		auto fnv1a64 = ContinueFnv1a64(kFnv64OffsetBasis, data, size);
		return fnv1a64;
	}
}
