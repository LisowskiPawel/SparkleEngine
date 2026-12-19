#include "World/Extraction/RenderFrameSubmissionExtractor.h"

#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <algorithm>
#include <cstring>

namespace ECS
{
	RenderFrameSubmission RenderFrameSubmissionExtractor::Extract(const GameWorldState* state, const WorldReadView& readView, std::uint64_t sceneGeneration, std::uint64_t frameId)
	{
		RenderFrameSubmission submission;
		BeginFrame(submission, sceneGeneration, frameId);
		if (!state)
		{
			m_resourcePublisher.Publish({}, {}, nullptr, submission.Scene.Structural);
			return submission;
		}
		submission.Camera = BuildViewCamera(readView);

		m_resourcePublisher.Publish(state->m_meshInstanceGroups, readView.GetSkyEnvironment(), &state->m_resources, submission.Scene.Structural);
		ExtractMeshes(*state, state->m_resources, submission.Scene);
		ExtractSkinning(*state, submission.Scene.Dynamic);
		ExtractLights(readView, state->m_meshFrame.size(), static_cast<std::uint32_t>(sceneGeneration), submission.Scene.Dynamic);
		return submission;
	}

	void RenderFrameSubmissionExtractor::BeginFrame(RenderFrameSubmission& submission, std::uint64_t sceneGeneration, std::uint64_t frameId)
	{
		submission.FrameId = frameId;
		submission.Scene.Structural.SceneGeneration = sceneGeneration;
		submission.Scene.Structural.SequenceNumber = ++m_sequence;
		submission.Scene.Structural.bResetScene = m_sceneGeneration != sceneGeneration;
		if (!submission.Scene.Structural.bResetScene)
		{
			return;
		}

		m_meshes.clear();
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

	static RenderObjectStaticData BuildStaticMesh(const MeshInstance& mesh, const LevelResources& resources, std::uint32_t generation)
	{
		return {
		    .Mesh = ImmutableRenderMeshHandle(mesh.MeshAssetId, generation, resources.Meshes[mesh.MeshResourceIndex]),
		    .Material = mesh.Material,
		    .Skeleton = RenderSkeletonAssetHandle(mesh.SkeletonAssetId),
		    .MeshKind = mesh.Kind,
		    .MeshAssetIndex = mesh.MeshAssetIndex,
		    .InstanceGroupIndex = mesh.InstanceGroupIndex};
	}

	static bool HasSameMeshState(const RenderObjectDynamicData& left, const RenderObjectDynamicData& right) noexcept
	{
		const bool bSameTransform = std::memcmp(&left.WorldMatrix, &right.WorldMatrix, sizeof(left.WorldMatrix)) == 0
		    && std::memcmp(&left.WorldInverseTranspose, &right.WorldInverseTranspose, sizeof(left.WorldInverseTranspose)) == 0;
		return bSameTransform && left.bVisible == right.bVisible;
	}

	void RenderFrameSubmissionExtractor::ExtractMeshes(const GameWorldState& state, const LevelResources& resources, RenderSceneUpdate& scene)
	{
		// Mesh components are installed in order and keep their dense indices for the published level.
		const auto meshes = state.m_registry.GetStorage<MeshInstance>().GetComponents();
		const auto& frame = state.m_meshFrame;
		if (scene.Structural.bResetScene)
		{
			scene.Structural.Creates.reserve(meshes.size());
			m_meshes.reserve(meshes.size());
			const auto generation = static_cast<std::uint32_t>(scene.Structural.SceneGeneration);
			for (std::size_t index = 0; index < meshes.size(); ++index)
			{
				const auto& object = frame[index];
				scene.Structural.Creates.push_back({object.Object, BuildStaticMesh(meshes[index], resources, generation)});
				m_meshes.push_back({meshes[index].Material, object});
			}
			scene.Dynamic.Objects.assign(frame.begin(), frame.end());
			return;
		}

		for (std::size_t index = 0; index < meshes.size(); ++index)
		{
			const auto& object = frame[index];
			auto& published = m_meshes[index];
			if (published.Material != meshes[index].Material)
			{
				published.Material = meshes[index].Material;
				scene.Structural.MaterialUpdates.push_back({object.Object, published.Material});
			}
			if (!HasSameMeshState(published.Dynamic, object))
			{
				published.Dynamic = object;
				scene.Dynamic.Objects.push_back(object);
			}
		}
	}

	void RenderFrameSubmissionExtractor::ExtractSkinning(const GameWorldState& state, RenderSceneDynamicData& dynamic)
	{
		const auto poses = state.m_animationEvaluation.GetPoseWork();
		const auto& skinning = state.m_registry.GetStorage<SkinningState>();
		const auto entities = skinning.GetEntities();
		const auto states = skinning.GetComponents();
		const auto meshes = state.GetMeshEntities();
		for (std::size_t index = 0; index < states.size(); ++index)
		{
			const auto slot = states[index].PoseSlot;
			if (slot >= poses.size())
			{
				continue;
			}
			const auto mesh = std::ranges::lower_bound(meshes, entities[index]);
			const auto& object = state.m_meshFrame[mesh - meshes.begin()];
			const auto& pose = poses[slot];
			const auto& clip = pose.Clip;
			const auto offset = static_cast<std::uint32_t>(dynamic.JointMatrices.size());
			dynamic.JointMatrices.insert(dynamic.JointMatrices.end(), pose.JointMatrices.begin(), pose.JointMatrices.end());

			dynamic.JointMatrixRanges.push_back(
			    {.Object = object.Object,
			        .Skeleton = RenderSkeletonAssetHandle(clip.targetSkeletonAssetId),
			        .Animation = RenderAnimationAssetHandle(clip.animationAssetId),
			        .JointMatrixOffset = offset,
			        .JointMatrixCount = static_cast<std::uint32_t>(pose.JointMatrices.size())});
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

	void GameWorldState::ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept
	{
		const auto entities = m_registry.GetStorage<MeshInstance>().GetEntities();
		for (std::uint32_t index = begin; index < end; ++index)
		{
			const auto entity = entities[index];
			const auto& transform = *m_registry.Get<WorldTransform>(entity);
			const auto& visibility = *m_registry.Get<Visibility>(entity);
			auto& slot = m_meshFrame[index];
			slot.Object = RenderObjectId::FromParts(index, sceneIdentity);
			slot.WorldMatrix = transform.Matrix;
			DirectX::XMStoreFloat3x4(&slot.WorldInverseTranspose, DirectX::XMLoadFloat4x4(&transform.InverseTranspose));
			slot.bVisible = visibility.bVisible;
		}
	}
}
