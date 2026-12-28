// Hands the Ozz archives stored inside skeleton and animation assets to the animation runtime.

#pragma once

#include <ozz/base/io/stream.h>

#include <cstdint>
#include <span>

// Leaves the stream at the start of the copied archive.
void FillOzzStream(ozz::io::MemoryStream& stream, std::span<const std::uint8_t> archive);
