#include "Scene/Preparation/RenderScenePreparation.h"

#include "Scene/RenderScene.h"
#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"
#include "Scene/Preparation/RenderScenePreparationInputResolver.h"
#include "Scene/Preparation/RenderScenePreparationRanges.h"
#include "Scene/Preparation/PreparedRenderScene.h"

RenderScenePreparation::RenderScenePreparation(enki::TaskScheduler* scheduler, GpuMeshCache& gpuMeshCache, TextureCache& textureCache) noexcept :
	m_scheduler(scheduler),
	m_gpuMeshCache(gpuMeshCache),
	m_textureCache(textureCache)
{
}

void RenderScenePreparation::Execute(RenderScene& scene, PreparedRenderScene& output)
{
	output.ResetForReuse();
	try
	{
		ResolveRenderScenePreparationInputs(scene, m_gpuMeshCache, m_textureCache, output);
		const auto lights = scene.GetLights();
		m_run.PreparedLights.resize(lights.size());
		PrepareRenderDeformation(scene, output, m_run.JointMatrixCopyRanges);
		PrepareRenderSceneRanges(m_scheduler, lights, m_run, output);
		CommitPreparedRenderLights(m_run.PreparedLights, output);
		scene.CommitContinuity(output, m_run.JointMatrixCopyRanges);
	}
	catch (...)
	{
		m_run.JointMatrixCopyRanges.clear();
		scene.ResetContinuity();
		output.ResetForReuse();
		throw;
	}
	m_run.JointMatrixCopyRanges.clear();
}
