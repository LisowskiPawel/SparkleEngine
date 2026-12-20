#include "Scene/Preparation/RenderScenePreparation.h"

#include "Scene/RenderScene.h"
#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"
#include "Scene/Preparation/RenderScenePreparationInputResolver.h"
#include "Scene/Preparation/RenderScenePreparationRanges.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <utility>

static void BuildRayTracingPlan(PreparedRenderScene& scene)
{
	auto& rayTracingInstances = scene.rayTracingInstances;

	rayTracingInstances.reserve(scene.primitives.size());

	for (std::uint32_t primitiveIndex = 0u; primitiveIndex < scene.primitives.size(); ++primitiveIndex)
	{
		const MeshDraw& draw = scene.primitives[primitiveIndex].Draw;
		if (!draw.Geometry.Mesh)
		{
			continue;
		}

		rayTracingInstances.push_back(RenderRayTracingInstance{.PrimitiveIndex = primitiveIndex, .GpuSceneSlot = draw.Source.GpuSceneSlot});
	}
}

RenderScenePreparation::RenderScenePreparation(enki::TaskScheduler* scheduler, GpuMeshCache& gpuMeshCache, TextureCache& textureCache) noexcept :
	m_scheduler(scheduler),
	m_gpuMeshCache(gpuMeshCache),
	m_textureCache(textureCache)
{
}

void RenderScenePreparation::Execute(RenderScene& scene, PreparedRenderScene& output)
{
	m_run.PreparedScene = std::move(output);
	m_run.Deformation.JointMatrices = std::move(m_run.PreparedScene.jointMatrices);
	m_run.Deformation.PreviousJointMatrices = std::move(m_run.PreparedScene.previousJointMatrices);
	m_run.PreparedScene.ResetForReuse();

	try
	{
		ResolveRenderScenePreparationInputs(scene, m_gpuMeshCache, m_textureCache, m_run);
		PrepareRenderDeformation(scene, m_run.ResolvedPrimitives, m_run.Deformation);
		PrepareRenderSceneRanges(m_scheduler, m_run);
		CommitPreparedRenderLights(m_run.PreparedLights, m_run.PreparedScene);
		BuildRayTracingPlan(m_run.PreparedScene);
		scene.CommitContinuity(m_run.PreparedScene.primitives, m_run.Deformation);
		m_run.PreparedScene.jointMatrices = std::move(m_run.Deformation.JointMatrices);
		m_run.PreparedScene.previousJointMatrices = std::move(m_run.Deformation.PreviousJointMatrices);
	}
	catch (...)
	{
		scene.ResetContinuity();
		m_run.PreparedScene.ResetForReuse();
		FinishRun(output);
		throw;
	}

	FinishRun(output);
}

void RenderScenePreparation::FinishRun(PreparedRenderScene& output) noexcept
{
	m_run.Lights = {};
	m_run.Deformation.JointMatrixCopyRanges.clear();
	output = std::move(m_run.PreparedScene);
}
