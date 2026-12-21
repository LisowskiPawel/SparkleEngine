#include "Animation/AnimationEvaluationStorage.h"

#include "Core/Public/Diagnostics/Error.h"
#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "World/ECS/Components/RenderingComponents.h"

#include <ozz/animation/runtime/local_to_model_job.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace ECS
{
	void AnimationEvaluationStorage::Prepare(
		std::span<const WorldMeshReadData> meshes,
		std::span<const MeshInstance> bindings,
		std::vector<AnimationClipResource> clips,
		std::vector<SkeletonResource> skeletons,
		std::uint32_t sceneIdentity)
	{
		// Archive admission resolves each clip against this skeleton order.
		m_skeletons = std::move(skeletons);
		m_poseWork.reserve(clips.size());
		for (auto& clip : clips)
		{
			m_poseWork.push_back({.Clip = std::move(clip)});
		}
		BindSkinningOutputs(meshes, bindings, sceneIdentity);
	}

	void AnimationEvaluationStorage::BindPoseOutput(PoseWorkSlot& pose)
	{
		const auto& skeleton = m_skeletons[pose.Clip.skeletonIndex];
		const auto jointCount = skeleton.joints.size();
		const auto offset = m_jointMatrices.size();
		if (jointCount > InvalidJointOffset - offset)
		{
			throw Diagnostics::Error("Scene joint matrices exceed the render submission range.");
		}
		pose.Context = std::make_unique<ozz::animation::SamplingJob::Context>(skeleton.evaluation.num_joints());
		pose.LocalTransforms.resize(skeleton.evaluation.num_soa_joints());
		pose.ModelSpaceTransforms.resize(skeleton.evaluation.num_joints());
		m_jointMatrices.resize(offset + jointCount);
		pose.JointMatrixOffset = static_cast<std::uint32_t>(offset);
	}

	void AnimationEvaluationStorage::BindSkinningOutputs(std::span<const WorldMeshReadData> meshes, std::span<const MeshInstance> bindings, std::uint32_t sceneIdentity)
	{
		for (std::uint32_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex)
		{
			if (meshes[meshIndex].Kind != SceneMeshKind::Skeletal)
			{
				continue;
			}
			const auto& mesh = bindings[meshIndex];
			const auto pose = std::ranges::find_if(
				m_poseWork,
				[&](const PoseWorkSlot& work)
				{
					const bool bMatchesSkeleton = m_skeletons[work.Clip.skeletonIndex].assetId == mesh.SkeletonAssetId;
					return bMatchesSkeleton && work.Clip.sourceInstanceId == mesh.Source.SourceInstanceId;
				});
			if (pose == m_poseWork.end())
			{
				continue;
			}
			if (pose->JointMatrixOffset == InvalidJointOffset)
			{
				BindPoseOutput(*pose);
			}
			m_jointMatrixRanges.push_back({
				.Object = RenderObjectId::FromParts(meshIndex, sceneIdentity),
				.JointMatrixOffset = pose->JointMatrixOffset,
				.JointMatrixCount = static_cast<std::uint32_t>(m_skeletons[pose->Clip.skeletonIndex].joints.size())
			});
		}
	}

	bool AnimationEvaluationStorage::EvaluatePose(PoseWorkSlot& pose)
	{
		const auto& clip = pose.Clip;
		const auto& skeleton = m_skeletons[clip.skeletonIndex];
		if (!std::isfinite(pose.TimeSeconds))
		{
			return false;
		}
		ozz::animation::SamplingJob sampling;
		sampling.animation = &clip.animation;
		sampling.context = pose.Context.get();
		sampling.ratio = clip.durationSeconds > 0.0f ? std::clamp(pose.TimeSeconds / clip.durationSeconds, 0.0f, 1.0f) : 0.0f;
		sampling.output = ozz::make_span(pose.LocalTransforms);
		ozz::animation::LocalToModelJob hierarchy;
		hierarchy.skeleton = &skeleton.evaluation;
		hierarchy.input = ozz::make_span(pose.LocalTransforms);
		hierarchy.output = ozz::make_span(pose.ModelSpaceTransforms);
		if (!sampling.Run() || !hierarchy.Run())
		{
			return false;
		}
		// Workers own disjoint palette ranges in the already allocated buffer.
		const auto matrices = std::span(m_jointMatrices).subspan(pose.JointMatrixOffset, skeleton.joints.size());
		for (std::size_t index = 0; index < matrices.size(); ++index)
		{
			const auto& joint = skeleton.joints[index];
			const auto& model = pose.ModelSpaceTransforms[joint.evaluationJointIndex];
			DirectX::XMFLOAT4X4 rowModel;
			for (int row = 0; row < 4; ++row)
			{
				ozz::math::StorePtrU(model.cols[row], rowModel.m[row]);
			}
			const auto inverseBind = DirectX::XMLoadFloat4x4(&joint.inverseBindMatrix);
			const auto modelTransform = DirectX::XMLoadFloat4x4(&rowModel);
			const auto palette = DirectX::XMMatrixMultiply(inverseBind, modelTransform);
			DirectX::XMStoreFloat4x4(&matrices[index], palette);
		}
		return true;
	}

	bool AnimationEvaluationStorage::Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds)
	{
		for (auto& work : std::span(m_poseWork).subspan(begin, end - begin))
		{
			if (work.JointMatrixOffset == InvalidJointOffset)
			{
				continue;
			}
			const float duration = work.Clip.durationSeconds;
			if (duration > 0.0f)
			{
				work.TimeSeconds = std::fmod(work.TimeSeconds + deltaSeconds, duration);
			}
			if (!EvaluatePose(work))
			{
				return false;
			}
		}
		return true;
	}

	void AnimationEvaluationStorage::PublishSkinning(RenderSceneUpdate& scene) const
	{
		scene.Dynamic.JointMatrices = m_jointMatrices;
		if (scene.Structural.bResetScene)
		{
			scene.Structural.JointMatrixRanges = m_jointMatrixRanges;
		}
	}
}
