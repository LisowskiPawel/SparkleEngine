// Answers how the texels of a pixel format are laid out and what they can be used for.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"

#include <cstdint>

bool PixelFormatHasColorAspect(PixelFormat format) noexcept;
bool IsColorAttachmentPixelFormat(PixelFormat format) noexcept;
bool IsDepthStencilPixelFormat(PixelFormat format) noexcept;

// Zero for block-compressed formats.
std::uint32_t PixelFormatBytesPerTexel(PixelFormat format) noexcept;
std::uint64_t PixelFormatRowBytes(PixelFormat format, std::uint32_t width) noexcept;
