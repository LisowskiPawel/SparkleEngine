#pragma once

#include "Core/Public/Math/MathUtils.h"

#include <cstddef>
#include <cstdint>

struct RecordingUploadCursor final
{
	std::size_t PageIndex = 0;
	std::uint64_t UsedBytes = 0;

	std::uint64_t FindRange(std::size_t pageCount, std::uint64_t size, std::uint64_t alignment, auto capacity)
	{
		auto offset = MathUtils::AlignUp(UsedBytes, alignment);
		for (; PageIndex < pageCount; ++PageIndex)
		{
			const auto available = capacity(PageIndex);
			if (offset <= available && size <= available - offset)
			{
				return offset;
			}
			UsedBytes = offset = 0;
		}
		return 0;
	}
};
