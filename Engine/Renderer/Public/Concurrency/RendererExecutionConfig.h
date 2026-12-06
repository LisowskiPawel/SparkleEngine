#pragma once

#include "RendererAPI.h"

#include <cstdint>

struct enkiTaskScheduler;

struct SPARKLE_RENDERER_API RendererExecutionConfig final
{
	static constexpr std::uint32_t FrameQueueCapacity = 2;

	bool bEnableUiRenderPackets = false;
	// Borrowed from the application host; null selects direct frame kernels.
	enkiTaskScheduler* FrameScheduler = nullptr;
	enkiTaskScheduler* IoScheduler = nullptr;
	enkiTaskScheduler* BackgroundScheduler = nullptr;

	void Validate() const;
};
