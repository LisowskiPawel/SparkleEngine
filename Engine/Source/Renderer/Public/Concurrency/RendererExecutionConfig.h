#pragma once

#include "Renderer/Public/RendererAPI.h"

#include <cstdint>

namespace enki
{
	class TaskScheduler;
}

struct SPARKLE_RENDERER_API RendererExecutionConfig final
{
	static constexpr std::uint32_t FrameQueueCapacity = 2;

	bool bEnableUiRenderPackets = false;
	// Borrowed from the application host; null selects direct frame kernels.
	enki::TaskScheduler* FrameScheduler = nullptr;
	enki::TaskScheduler* IoScheduler = nullptr;
	enki::TaskScheduler* BackgroundScheduler = nullptr;

	void Validate() const;
};
