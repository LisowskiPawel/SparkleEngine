#include "World/Extraction/RenderFrameSubmissionExtractor.h"

#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

namespace ECS
{
	static bool HasSameSky(const std::optional<SceneSkyDesc>& left, const std::optional<SceneSkyDesc>& right) noexcept
	{
		if (left.has_value() != right.has_value())
		{
			return false;
		}
		if (!left)
		{
			return true;
		}

		return left->bEnabled == right->bEnabled && left->color.x == right->color.x && left->color.y == right->color.y && left->color.z == right->color.z && left->brightness == right->brightness
			&& left->skyTexture.texturePath == right->skyTexture.texturePath && left->skyTexture.textureGroup == right->skyTexture.textureGroup;
	}

	RenderFrameSubmission RenderFrameSubmissionExtractor::Extract(GameWorldState* state, const WorldReadView& readView, std::uint64_t sceneGeneration, std::uint64_t frameId)
	{
		RenderFrameSubmission submission;
		auto& delta = submission.Scene.Structural;
		submission.FrameId = frameId;
		delta.SceneGeneration = sceneGeneration;
		delta.SequenceNumber = m_sequence + 1;
		delta.bResetScene = m_sceneGeneration != sceneGeneration;
		if (state)
		{
			submission.Camera = BuildViewCamera(readView);
			state->m_animationEvaluation.BuildSkinningSubmission(static_cast<std::uint32_t>(sceneGeneration), submission.Scene.Dynamic);
			ExtractLights(readView, state->m_meshFrame.size(), static_cast<std::uint32_t>(sceneGeneration), submission.Scene.Dynamic);
			ExtractMeshes(*state, submission.Scene);
			PublishSceneResources(state->m_meshInstanceGroups, readView.GetSkyEnvironment(), &state->m_resources, delta);
			CommitMeshPublication(*state, submission.Scene);
		}
		else
		{
			PublishSceneResources({}, {}, nullptr, delta);
		}
		m_sequence = delta.SequenceNumber;
		m_sceneGeneration = sceneGeneration;
		return submission;
	}

	void RenderFrameSubmissionExtractor::PublishSceneResources(
		std::span<const SceneMeshInstanceGroupKind> instanceGroups,
		const std::optional<SceneSkyDesc>& sky,
		const LevelResources* resources,
		RenderSceneDelta& delta)
	{
		const auto sceneIdentity = static_cast<std::uint32_t>(delta.SceneGeneration);
		if (delta.bResetScene)
		{
			delta.InstanceGroups.assign(instanceGroups.begin(), instanceGroups.end());
			delta.Materials = resources ? resources->CaptureMaterials(sceneIdentity) : RenderMaterialTable{};
		}

		if (!delta.bResetScene && HasSameSky(sky, m_publishedSky))
		{
			return;
		}
		delta.Sky.bPublished = true;
		delta.Sky.Value = sky;
		m_publishedSky = sky;
	}

	RenderViewCameraData RenderFrameSubmissionExtractor::BuildViewCamera(const WorldReadView& readView) noexcept
	{
		const auto* camera = readView.GetActiveCamera();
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
			.MeshAssetIndex = binding.MeshAssetIndex,
			.InstanceGroupIndex = binding.InstanceGroupIndex
		};
	}

	void RenderFrameSubmissionExtractor::ExtractMeshes(const GameWorldState& state, RenderSceneUpdate& scene)
	{
		// The installed meshes, bindings and worker outputs share the same dense order.
		const auto meshes = state.m_registry.Meshes.GetComponents();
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

	void RenderFrameSubmissionExtractor::ExtractLights(const WorldReadView& readView, std::size_t meshCount, std::uint32_t generation, RenderSceneDynamicData& dynamic)
	{
		const auto lights = readView.GetLights();
		dynamic.Lights.reserve(lights.size());
		for (std::size_t index = 0; index < lights.size(); ++index)
		{
			const auto object = RenderObjectId::FromParts(static_cast<std::uint32_t>(meshCount + index), generation);
			dynamic.Lights.push_back({object, lights[index].Description});
		}
	}
}
