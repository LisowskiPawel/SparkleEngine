// Splits a loop among a worker lane and the thread that asks for it.

#pragma once

#include "Platform/Public/PlatformAPI.h"

#include <TaskScheduler.h>
#include <cstdint>
#include <functional>

// Returns once the body has run for every index below the count, in ranges of at least minimumRange indices each.
// A null lane, or a count that fills only one range, runs on the caller. The caller must be a thread of the lane.
SPARKLE_PLATFORM_API void ParallelFor(enki::TaskScheduler* lane, std::uint32_t count, std::uint32_t minimumRange, const std::function<void(std::uint32_t begin, std::uint32_t end)>& body);
