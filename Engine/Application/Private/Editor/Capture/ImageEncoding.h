#pragma once

#include "RHI/Public/Formats/PixelFormat.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct ImageBufferView final
{
	std::span<const std::byte> Pixels;
	std::uint32_t Width = 0u;
	std::uint32_t Height = 0u;
	std::uint32_t RowPitch = 0u;
	PixelFormat Format = PixelFormat::Unknown;
};

namespace ImageEncoding
{
	bool EncodeBmp(const ImageBufferView& image, std::vector<std::byte>& encodedBytes, std::string& errorMessage);
}
