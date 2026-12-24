#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

struct FrameGraphTextureHistory final
{
	FrameGraphTextureHandle Previous = {};
	FrameGraphTextureHandle Current = {};

	bool IsValid() const noexcept { return Previous.IsValid() && Current.IsValid(); }

	bool operator==(const FrameGraphTextureHistory&) const noexcept = default;
};
