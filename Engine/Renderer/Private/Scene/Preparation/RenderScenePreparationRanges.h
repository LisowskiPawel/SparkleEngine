#pragma once

namespace enki
{
	class TaskScheduler;
}

struct RenderScenePreparationRun;

void PrepareRenderSceneRanges(enki::TaskScheduler* scheduler, RenderScenePreparationRun& run);
