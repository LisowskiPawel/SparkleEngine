#pragma once

#include <span>

namespace enki
{
	class TaskScheduler;
}

struct RenderScenePreparationRun;
struct PreparedRenderScene;
struct RenderLightData;

void PrepareRenderSceneRanges(enki::TaskScheduler* scheduler, std::span<const RenderLightData> lights, RenderScenePreparationRun& run, PreparedRenderScene& output);
