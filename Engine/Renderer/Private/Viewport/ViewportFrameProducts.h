#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

struct ViewportFrameProducts final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent RenderExtent;
	RenderViewportExtent OutputExtent;
	FrameGraphTextureHandle FinalColorLdr;
	FrameGraphTextureHandle SceneDepth;
	FrameGraphTextureHandle Normals;
	FrameGraphTextureHandle Radiance;

	FrameGraphTextureHandle FindTexture(RenderOutputFlags output) const noexcept
	{
		switch (output)
		{
			case RenderOutputFlags::FinalColorLdr:
				return FinalColorLdr;
			case RenderOutputFlags::SceneDepth:
				return SceneDepth;
			case RenderOutputFlags::Normals:
				return Normals;
			case RenderOutputFlags::Radiance:
				return Radiance;
			default:
				return {};
		}
	}
};
