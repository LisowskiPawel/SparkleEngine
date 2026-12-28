// Keeps GPU textures and buffers alive between frames and hands one out by description to whoever needs it next.

#pragma once

#include "FrameGraph/Resources/PooledResource.h"

#include <cstdint>
#include <string_view>
#include <vector>

class DynamicRhi;

class TransientResourcePool final
{
public:
	explicit TransientResourcePool(DynamicRhi& dynamicRhi) noexcept;

	TransientResourcePool(const TransientResourcePool&) = delete;
	TransientResourcePool& operator=(const TransientResourcePool&) = delete;
	TransientResourcePool(TransientResourcePool&&) = delete;
	TransientResourcePool& operator=(TransientResourcePool&&) = delete;

	// Returns a resource nothing else holds, creating one when none matches. Its previous contents are undefined.
	PooledResourceRef Acquire(const PooledResourceDesc& desc, std::string_view name);

	// Ends the frame: resources that stayed unused for several frames are released.
	void ReleaseUnused() noexcept;

private:
	struct Element final
	{
		PooledResourceRef Resource;
		std::uint64_t LastUsedFrame = 0;
	};

	// Long enough to ride out a feature toggling; short enough that a resize does not keep two sets of targets.
	static constexpr std::uint64_t UnusedFrameLimit = 3;

	DynamicRhi& m_dynamicRhi;
	std::vector<Element> m_elements;
	std::uint64_t m_frame = 0;
};
