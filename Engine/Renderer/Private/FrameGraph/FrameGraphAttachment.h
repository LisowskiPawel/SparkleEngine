#pragma once

#include "FrameGraphTextureHandle.h"

#include <cstdint>
#include <string_view>

enum class FrameGraphAttachmentLoadAction : std::uint8_t
{
	Load = 0,
	Clear = 1,
};

enum class FrameGraphDepthStencilAccess : std::uint8_t
{
	ReadOnly = 0,
	ReadWrite = 1,
};

struct FrameGraphAttachmentBinding final
{
	FrameGraphTextureHandle Handle = FrameGraphTextureHandle::Invalid();
	FrameGraphAttachmentLoadAction Load = FrameGraphAttachmentLoadAction::Load;
	FrameGraphDepthStencilAccess DepthStencilAccess = FrameGraphDepthStencilAccess::ReadWrite;
	std::string_view Label;
};
