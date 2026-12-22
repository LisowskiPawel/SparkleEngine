#include "World/Extraction/RenderFrameSubmissionExtractor.h"

#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <utility>

namespace ECS
{
	RenderFrameSubmission RenderFrameSubmissionExtractor::Extract(GameWorldState* state, std::uint64_t sceneGeneration, std::uint64_t frameId)
	{
		RenderFrameSubmission submission;
		auto& delta = submission.Scene.Structural;
		submission.FrameId = frameId;
		delta.SceneGeneration = sceneGeneration;
		delta.SequenceNumber = m_sequence + 1;
		delta.bResetScene = m_sceneGeneration != sceneGeneration;
		const auto sceneIdentity = static_cast<std::uint32_t>(sceneGeneration);
		if (state)
		{
			submission.Camera = BuildViewCamera(state->m_scene->Cameras.Get(state->m_scene->ActiveCamera));
			submission.Scene.Dynamic.JointMatrices = state->m_animationEvaluation.GetJointMatrices();
			ExtractLights(state->m_scene->Lights.GetComponents(), state->m_meshFrame.size(), sceneIdentity, submission.Scene.Dynamic);
			ExtractMeshes(*state, submission.Scene);
		}
		const std::optional<SceneSkyDesc> emptySky;
		PublishSky(state ? state->m_scene->Sky : emptySky, delta);
		if (delta.bResetScene)
		{
			delta.Materials = state ? state->m_resources.TakeRenderMaterials(sceneIdentity) : RenderMaterialTable{};
			if (state)
			{
				delta.InstanceGroups = std::move(state->m_meshInstanceGroups);
				delta.JointMatrixRanges = state->m_animationEvaluation.TakeJointMatrixRanges();
			}
		}
		if (state)
		{
			CommitMeshPublication(*state, submission.Scene);
		}
		m_sequence = delta.SequenceNumber;
		m_sceneGeneration = sceneGeneration;
		return submission;
	}

	void RenderFrameSubmissionExtractor::PublishSky(const std::optional<SceneSkyDesc>& sky, RenderSceneDelta& delta)
	{
		if (!delta.bResetScene && sky == m_publishedSky)
		{
			return;
		}
		delta.Sky.bPublished = true;
		delta.Sky.Value = sky;
		m_publishedSky = sky;
	}

	RenderViewCameraData RenderFrameSubmissionExtractor::BuildViewCamera(const WorldCameraReadData* camera) noexcept
	{
		if (!camera)
		{
			return {};
		}

		const auto& description = camera->Description;
		const CameraNavigationState pose{description.position, description.yawRadians, description.pitchRadians};
		return {
			.Position = pose.Position,
			.Direction = CameraNavigation::BuildDirection(pose),
			.FovYDegrees = description.fovYDegrees,
			.NearZ = description.nearZ,
			.FarZ = description.farZ,
			.ProjectionKind = description.projectionKind
		};
	}

	static RenderObjectStaticData BuildStaticMesh(const WorldMeshReadData& mesh, const MeshInstance& binding, const LevelResources& resources, std::uint32_t generation)
	{
		return {
			.Mesh = ImmutableRenderMeshHandle(mesh.MeshAssetId, generation, resources.Meshes[binding.MeshResourceIndex]),
			.Material = mesh.Material,
			.SkeletonAssetId = binding.SkeletonAssetId,
			.MeshKind = mesh.Kind,
			.InstanceGroupIndex = binding.InstanceGroupIndex
		};
	}

	void RenderFrameSubmissionExtractor::ExtractMeshes(const GameWorldState& state, RenderSceneUpdate& scene)
	{
		// The installed meshes, bindings and worker outputs share the same dense order.
		const auto meshes = state.m_scene->Meshes.GetComponents();
		const auto bindings = state.GetMeshBindings();
		auto& delta = scene.Structural;
		const auto& frame = state.m_meshFrame;
		if (delta.bResetScene)
		{
			delta.Creates.reserve(meshes.size());
			scene.Dynamic.Objects.reserve(meshes.size());
		}
		const auto generation = static_cast<std::uint32_t>(delta.SceneGeneration);
		for (std::size_t index = 0; index < meshes.size(); ++index)
		{
			const auto& mesh = meshes[index];
			const auto& entry = frame[index];
			if (delta.bResetScene)
			{
				const auto data = BuildStaticMesh(mesh, bindings[index], state.m_resources, generation);
				delta.Creates.push_back({entry.Object.Object, data});
			}
			else if (entry.PublishedMaterial != mesh.Material)
			{
				delta.MaterialUpdates.push_back({entry.Object.Object, mesh.Material});
			}
			if (delta.bResetScene || entry.bPendingUpdate)
			{
				scene.Dynamic.Objects.push_back(entry.Object);
			}
		}
	}

	void RenderFrameSubmissionExtractor::CommitMeshPublication(GameWorldState& state, const RenderSceneUpdate& scene) noexcept
	{
		auto& frame = state.m_meshFrame;
		const auto& delta = scene.Structural;
		for (const auto& create : delta.Creates)
		{
			frame[create.Object.GetValue()].PublishedMaterial = create.Static.Material;
		}
		for (const auto& update : delta.MaterialUpdates)
		{
			frame[update.Object.GetValue()].PublishedMaterial = update.Material;
		}
		for (const auto& update : scene.Dynamic.Objects)
		{
			frame[update.Object.GetValue()].bPendingUpdate = false;
		}
	}

	void RenderFrameSubmissionExtractor::ExtractLights(std::span<const WorldLightReadData> lights, std::size_t meshCount, std::uint32_t generation, RenderSceneDynamicData& dynamic)
	{
		dynamic.Lights.reserve(lights.size());
		for (std::size_t index = 0; index < lights.size(); ++index)
		{
			const auto object = RenderObjectId::FromParts(static_cast<std::uint32_t>(meshCount + index), generation);
			dynamic.Lights.push_back({object, lights[index].Description});
		}
	}
}
