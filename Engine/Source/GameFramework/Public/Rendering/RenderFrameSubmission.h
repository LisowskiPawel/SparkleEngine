// Everything the game thread hands the renderer for one frame.

#pragma once

#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"

#include <cstdint>

struct RenderFrameSubmission final
{
	std::uint64_t FrameId = 0;
	RenderSceneUpdate Scene;
	RenderViewCameraData Camera;
};
