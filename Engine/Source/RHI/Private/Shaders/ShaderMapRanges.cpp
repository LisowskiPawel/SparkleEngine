// Checks that references inside a cooked shader file stay within it.

#include "Shaders/ShaderMapRanges.h"

namespace ShaderMapRanges
{
	bool ContainsRange(std::size_t size, std::uint32_t offset, std::uint32_t count) noexcept
	{
		const bool bContainsRange = offset <= size && count <= size - offset;
		return bContainsRange;
	}

	bool ContainsString(std::span<const std::uint8_t> table, ShaderMapStringRef ref) noexcept
	{
		const auto tableSize = table.size();
		const bool bContainsString = ContainsRange(tableSize, ref.OffsetInBytes, ref.SizeInBytes);
		return bContainsString;
	}

	bool ContainsCode(std::span<const std::uint8_t> blob, ShaderCodeBlobRef ref) noexcept
	{
		const bool bContainsCode = ref.IsValid() && ContainsRange(blob.size(), ref.OffsetInBytes, ref.SizeInBytes);
		return bContainsCode;
	}
}
