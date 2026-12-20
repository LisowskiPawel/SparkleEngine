#pragma once

#include "Scene/Preparation/RenderScenePreparationRun.h"

class GpuMeshCache;
class RenderScene;
struct enkiTaskScheduler;
class TextureCache;
struct PreparedRenderScene;

class RenderScenePreparation final
{
public:
	RenderScenePreparation(enkiTaskScheduler* scheduler, GpuMeshCache& gpuMeshCache, TextureCache& textureCache) noexcept;

	RenderScenePreparation(const RenderScenePreparation&) = delete;
	RenderScenePreparation& operator=(const RenderScenePreparation&) = delete;
	RenderScenePreparation(RenderScenePreparation&&) = delete;
	RenderScenePreparation& operator=(RenderScenePreparation&&) = delete;

	void Execute(RenderScene& scene, PreparedRenderScene& output);

private:
	void FinishRun(PreparedRenderScene& output) noexcept;

	enkiTaskScheduler* m_scheduler;
	const GpuMeshCache& m_gpuMeshCache;
	const TextureCache& m_textureCache;
	RenderScenePreparationRun m_run;
};
