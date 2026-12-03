#include "PCH.h"
#include "World/Extraction/RenderFrameSubmissionExtractor.h"

#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

namespace ECS
{
	RenderFrameSubmission RenderFrameSubmissionExtractor::Extract(
	    const GameWorldState* state,
	    const LevelResources* resources,
	    const WorldReadView& readView,
	    std::uint64_t sceneGeneration,
	    std::uint64_t frameId)
	{
		RenderFrameSubmission submission;
		BeginFrame(submission, sceneGeneration, frameId);
		if (!state)
		{
			m_resourcePublisher.Publish({}, {}, nullptr, submission.Scene.Structural);
			return submission;
		}
		submission.View.Camera = BuildViewCamera(readView);

		const auto meshes = state->GetExtractedMeshes();
		m_objectExtractor.Extract(meshes, m_identities, submission.Scene.Structural);
		const auto meshGroups = state->GetExtractedMeshGroups();
		const auto sky = state->ReadSkyEnvironment();
		m_resourcePublisher.Publish(meshGroups, sky, resources, submission.Scene.Structural);
		m_dynamicExtractor.ExtractObjects(meshes, m_objectExtractor, submission.Scene.Dynamic);

		m_dynamicExtractor.ExtractSkinning(
		    state->m_registry.GetStorage<SkinningState>(),
		    state->m_registry.GetStorage<AnimationState>(),
		    state->m_animationEvaluation,
		    resources->Skeletons,
		    meshes,
		    m_objectExtractor,
		    submission.Scene.Dynamic);

		m_dynamicExtractor.ExtractLights(readView, m_identities, submission.Scene.Dynamic);
		return submission;
	}

	void RenderFrameSubmissionExtractor::BeginFrame(RenderFrameSubmission& submission, std::uint64_t sceneGeneration, std::uint64_t frameId)
	{
		submission.FrameId = frameId;
		submission.Scene.Structural.SceneGeneration = sceneGeneration;
		submission.Scene.Structural.SequenceNumber = ++m_sequence;
		submission.Scene.Structural.bResetScene = m_sceneGeneration != sceneGeneration;
		submission.View.bCameraCut = submission.Scene.Structural.bResetScene;
		if (!submission.Scene.Structural.bResetScene)
		{
			return;
		}

		m_identities.BeginScene();
		m_objectExtractor.BeginScene();
		m_dynamicExtractor.BeginScene();
		m_sceneGeneration = sceneGeneration;
	}

	RenderViewCameraData RenderFrameSubmissionExtractor::BuildViewCamera(const WorldReadView& readView) noexcept
	{
		for (const WorldCameraReadData& camera : readView.GetCameras())
		{
			if (!camera.bActive)
			{
				continue;
			}

			return {
			    .Position = camera.LocalTransform.GetTranslation(),
			    .Direction = camera.Direction,
			    .FovYDegrees = camera.Description.fovYDegrees,
			    .AspectRatio = camera.AspectRatio,
			    .NearZ = camera.Description.nearZ,
			    .FarZ = camera.Description.farZ,
			    .ProjectionKind = camera.Description.projectionKind};
		}
		return {};
	}
}
