// Describes a buffer a frame creates or registers.

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

struct FrameGraphBufferDesc
{
	std::string Name;
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;

	static FrameGraphBufferDesc Create(std::string_view name, std::uint64_t sizeInBytes, std::uint32_t strideInBytes = 0) noexcept
	{
		auto frameGraphBufferDesc = FrameGraphBufferDesc{std::string(name), sizeInBytes, strideInBytes};
		return frameGraphBufferDesc;
	}
};
